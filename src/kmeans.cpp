#include "vectorforge/kmeans.hpp"
#include "vectorforge/metrics.hpp"
#include "vectorforge/parallel.hpp"
#include <algorithm>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>

namespace vf {

std::size_t nearest_centroid(const float* point, const float* centroids,
                             std::size_t k, std::size_t dim, float* out_dist2) {
    std::size_t best = 0;
    float best_d = euclidean_distance_squared(point, centroids, dim);
    for (std::size_t c = 1; c < k; ++c) {
        float d = euclidean_distance_squared(point, centroids + c * dim, dim);
        if (d < best_d) {
            best = c;
            best_d = d;
        }
    }
    if (out_dist2) {
        *out_dist2 = best_d;
    }
    return best;
}

namespace {

// Starting centroids: k distinct random data points.
void init_random(const float* data, std::size_t n, std::size_t dim, std::size_t k,
                 std::mt19937& rng, std::vector<float>& centroids) {
    std::vector<std::size_t> idx(n);
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), rng);
    for (std::size_t c = 0; c < k; ++c) {
        std::copy(data + idx[c] * dim, data + (idx[c] + 1) * dim, centroids.begin() + c * dim);
    }
}

// Starting centroids chosen by k-means++.
void init_plus_plus(const float* data, std::size_t n, std::size_t dim, std::size_t k,
                    std::mt19937& rng, std::vector<float>& centroids, std::size_t threads) {
    std::size_t first = std::uniform_int_distribution<std::size_t>(0, n - 1)(rng);
    std::copy(data + first * dim, data + (first + 1) * dim, centroids.begin());

    std::vector<double> min_d2(n);
    parallel_for(n, threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i)
            min_d2[i] = euclidean_distance_squared(data + i * dim, centroids.data(), dim);
    });

    for (std::size_t c = 1; c < k; ++c) {
        const double total = std::accumulate(min_d2.begin(), min_d2.end(), 0.0);
        std::size_t pick;
        if (total > 0.0) {
            pick = std::discrete_distribution<std::size_t>(min_d2.begin(), min_d2.end())(rng);
        } else {
            pick = std::uniform_int_distribution<std::size_t>(0, n - 1)(rng);
        }
        std::copy(data + pick * dim, data + (pick + 1) * dim, centroids.begin() + c * dim);

        parallel_for(n, threads, [&](std::size_t begin, std::size_t end) {
            for (std::size_t i = begin; i < end; ++i) {
                const double d = euclidean_distance_squared(
                    data + i * dim, centroids.data() + c * dim, dim);
                if (d < min_d2[i]) min_d2[i] = d;
            }
        });
    }
}

}  // namespace

KMeansResult kmeans(const float* data, std::size_t n, std::size_t dim, std::size_t k,
                    const KMeansOptions& options) {
    if (n == 0 || dim == 0 || k == 0 || k > n) {
        throw std::invalid_argument("kmeans: invalid n, dim, or k");
    }

    KMeansResult r;
    r.k = k;
    r.dim = dim;
    r.centroids.resize(k * dim);
    r.assignments.assign(n, std::numeric_limits<std::uint32_t>::max());

    std::mt19937 rng(options.seed);
    if (options.plus_plus) {
                init_plus_plus(data, n, dim, k, rng, r.centroids, options.threads);
    } else {
        init_random(data, n, dim, k, rng, r.centroids);
    }

    auto assign = [&]() -> std::size_t {
        std::vector<std::uint32_t> nearest(n);
        std::vector<float> dist(n);
        parallel_for(n, options.threads, [&](std::size_t begin, std::size_t end) {
            for (std::size_t i = begin; i < end; ++i)
                nearest[i] = static_cast<std::uint32_t>(nearest_centroid(
                    data + i * dim, r.centroids.data(), k, dim, &dist[i]));
        });
        std::size_t changed = 0;
        double inertia = 0.0;
        for (std::size_t i = 0; i < n; ++i) {   // serial
            if (nearest[i] != r.assignments[i]) { r.assignments[i] = nearest[i]; ++changed; }
            inertia += dist[i];
        }
        r.inertia = inertia;
        return changed;
    };

    auto update = [&]() {
        std::vector<double> sums(k * dim, 0.0);
        std::vector<std::size_t> counts(k, 0);

        for (std::size_t i = 0; i < n; ++i) {
            std::uint32_t c = r.assignments[i];
            ++counts[c];
            const float* pt = data + i * dim;
            double* sum_c = sums.data() + static_cast<std::size_t>(c) * dim;
            for (std::size_t j = 0; j < dim; ++j) {
                sum_c[j] += static_cast<double>(pt[j]);
            }
        }

        for (std::size_t c = 0; c < k; ++c) {
            if (counts[c] == 0) continue;  // empty cluster keeps its old centroid
            const double* sum_c = sums.data() + c * dim;
            float* cent_c = r.centroids.data() + c * dim;
            double inv = 1.0 / static_cast<double>(counts[c]);
            for (std::size_t j = 0; j < dim; ++j) {
                cent_c[j] = static_cast<float>(sum_c[j] * inv);
            }
        }
    };

    assign();  // first assignment

    for (std::size_t iter = 1; iter <= options.max_iterations; ++iter) {
        update();
        std::size_t changed = assign();
        r.iterations = iter;
        if (changed == 0) {
            r.converged = true;
            break;
        }
    }

    return r;
}

}  // namespace vf