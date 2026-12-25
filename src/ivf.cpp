#include "vectorforge/ivf.hpp"
#include "vectorforge/kmeans.hpp"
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
    centroids_ = kmeans(train.data(), count, dim, params.nlist, o).centroids;
    if (metric_ == Metric::Cosine) {
        for (std::size_t i = 0; i < params.nlist; ++i) {
            normalize(centroids_.data() + i * dim, dim);
        }
    }

    lists_.resize(params.nlist);
    std::vector<float> temp(dim);
    for (std::size_t i = 0; i < n; ++i) {
        const float* vec = store_.get(i);
        std::copy(vec, vec + dim, temp.begin());
        if (metric_ == Metric::Cosine) {
            normalize(temp.data(), dim);
        }
        std::size_t c = nearest_centroid(temp.data(), centroids_.data(), params.nlist, dim);
        lists_[c].push_back(i);
    }
}

std::vector<Neighbor> IVFIndex::search(const float* query, std::size_t k,
                                       std::size_t nprobe) const {
    if (nprobe == 0) {
        throw std::invalid_argument("IVFIndex::search: nprobe must be > 0");
    }
    nprobe = std::min(nprobe, nlist());
    std::vector<std::pair<float, std::size_t>> order;
    for (std::size_t c = 0; c < nlist(); ++c) {
        float dist = distance(metric_, query, centroids_.data() + c * store_.dimension(), store_.dimension());
        order.push_back({dist, c});
    }
    std::partial_sort(order.begin(), order.begin() + nprobe, order.end());
    TopK top(k);
    for (std::size_t i = 0; i < nprobe; ++i) {
        std::size_t c = order[i].second;
        for (std::size_t idx : lists_[c]) {
            float dist = distance(metric_, query, store_.get(idx), store_.dimension());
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

}  // namespace vf
