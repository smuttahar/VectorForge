#include "vectorforge/ivf.hpp"
#include "vectorforge/kmeans.hpp"
#include "vectorforge/parallel.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>

namespace vf {

namespace {
void normalize(float* v, std::size_t dim) {
    const float len = norm(v, dim);
    if (len > 0.0f) {
        for (std::size_t i = 0; i < dim; ++i) v[i] /= len;
    }
}
}  // namespace

IVFIndex::IVFIndex(const VectorStore& store, Metric metric, const IVFParams& params)
    : store_(store), metric_(metric) {
    const std::size_t n = store_.size();
    const std::size_t dim = store_.dimension();
    if (params.nlist == 0 || params.nlist > n) {
        throw std::invalid_argument("IVFIndex: invalid nlist");
    }
    std::vector<std::size_t> idx(n);
    std::iota(idx.begin(), idx.end(), 0);
    std::mt19937 rng(params.seed);
    std::shuffle(idx.begin(), idx.end(), rng);
    const std::size_t count = std::min(n, std::max(params.train_size, params.nlist));

    std::vector<float> train(count * dim);
    for (std::size_t i = 0; i < count; ++i) {
        const float* vec = store_.get(idx[i]);
        std::copy(vec, vec + dim, train.begin() + i * dim);
        if (metric_ == Metric::Cosine) {
            normalize(train.data() + i * dim, dim);
        }
    }

    KMeansOptions o;
    o.max_iterations = params.max_iterations;
    o.seed = params.seed;
    o.threads = params.threads;
    centroids_ = kmeans(train.data(), count, dim, params.nlist, o).centroids;
    if (metric_ == Metric::Cosine) {
        for (std::size_t i = 0; i < params.nlist; ++i) {
            normalize(centroids_.data() + i * dim, dim);
        }
    }

    lists_.resize(params.nlist);
    std::vector<std::size_t> list_of(n);
    parallel_for(n, params.threads, [&](std::size_t begin, std::size_t end) {
        std::vector<float> temp(dim);   // one buffer per thread
        for (std::size_t i = begin; i < end; ++i) {
            std::copy(store_.get(i), store_.get(i) + dim, temp.begin());
            if (metric_ == Metric::Cosine) normalize(temp.data(), dim);
            list_of[i] = nearest_centroid(temp.data(), centroids_.data(), params.nlist, dim);
        }
    });
    for (std::size_t i = 0; i < n; ++i) lists_[list_of[i]].push_back(i);
}

IVFIndex::IVFIndex(const VectorStore& store, Metric metric, std::vector<float> centroids,
                   std::vector<std::vector<std::size_t>> lists)
    : store_(store),
      metric_(metric),
      centroids_(std::move(centroids)),
      lists_(std::move(lists)) {
    const std::size_t n = store_.size();
    const std::size_t dim = store_.dimension();
    const std::size_t k_lists = lists_.size();

    if (k_lists == 0 || k_lists > n) {
        throw std::invalid_argument("IVFIndex: invalid lists size");
    }

    if (centroids_.size() != k_lists * dim) {
        throw std::invalid_argument("IVFIndex: centroids size does not match lists.size() * dim");
    }

    std::vector<std::size_t> seen(n, 0);
    std::size_t total = 0;
    for (const auto& bucket : lists_) {
        for (std::size_t idx : bucket) {
            if (idx >= n) {
                throw std::invalid_argument("IVFIndex: list index out of range");
            }
            if (++seen[idx] != 1) {
                throw std::invalid_argument("IVFIndex: duplicate index across lists");
            }
            ++total;
        }
    }
    if (total != n) {
        throw std::invalid_argument("IVFIndex: lists do not partition store");
    }
}

std::vector<std::size_t> IVFIndex::probe_order(const float* query, std::size_t nprobe) const {
    if (nprobe == 0) {
        throw std::invalid_argument("IVFIndex::probe_order: nprobe must be > 0");
    }
    const std::size_t dim = store_.dimension();
    const std::size_t num_lists = nlist();
    nprobe = std::min(nprobe, num_lists);

    std::vector<std::pair<float, std::size_t>> order;
    order.reserve(num_lists);
    for (std::size_t c = 0; c < num_lists; ++c) {
        const float dist = distance(metric_, query, centroids_.data() + c * dim, dim);
        order.push_back({dist, c});
    }
    std::partial_sort(order.begin(), order.begin() + nprobe, order.end());

    std::vector<std::size_t> lists_to_probe;
    lists_to_probe.reserve(nprobe);
    for (std::size_t i = 0; i < nprobe; ++i) {
        lists_to_probe.push_back(order[i].second);
    }
    return lists_to_probe;
}

std::size_t IVFIndex::candidates(const float* query, std::size_t nprobe) const {
    const auto probed = probe_order(query, nprobe);
    std::size_t total = 0;
    for (std::size_t c : probed) {
        total += lists_[c].size();
    }
    return total;
}

std::size_t IVFIndex::memory_bytes() const {
    std::size_t bytes = centroids_.capacity() * sizeof(float);
    bytes += lists_.capacity() * sizeof(std::vector<std::size_t>);
    for (const auto& bucket : lists_) {
        bytes += bucket.capacity() * sizeof(std::size_t);
    }
    return bytes;
}

std::vector<Neighbor> IVFIndex::search(const float* query, std::size_t k,
                                       std::size_t nprobe) const {
    const auto probed = probe_order(query, nprobe);
    const std::size_t dim = store_.dimension();

    TopK top(k);
    for (std::size_t c : probed) {
        for (std::size_t idx : lists_[c]) {
            const float dist = distance(metric_, query, store_.get(idx), dim);
            top.push(store_.id_at(idx), dist);
        }
    }
    return top.sorted();
}

std::vector<Neighbor> IVFIndex::search(const std::vector<float>& query, std::size_t k,
                                       std::size_t nprobe) const {
    if (query.size() != store_.dimension()) {
        throw std::invalid_argument("IVFIndex::search: query size does not match store dimension");
    }
    return search(query.data(), k, nprobe);
}

std::vector<std::vector<Neighbor>> IVFIndex::search_batch(
    const std::vector<float>& queries, std::size_t k,
    std::size_t nprobe, std::size_t threads) const {
    const std::size_t dim = store_.dimension();
    if (nprobe == 0 || queries.size() % dim != 0)
        throw std::invalid_argument("search_batch: bad nprobe or query size");

    std::vector<std::vector<Neighbor>> out(queries.size() / dim);
    parallel_for(out.size(), threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t q = begin; q < end; ++q)
            out[q] = search(queries.data() + q * dim, k, nprobe);
    });
    return out;
}

}  // namespace vf
