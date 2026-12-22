#include "vectorforge/datagen.hpp"
#include <random>
#include <stdexcept>

namespace vf {

Dataset generate_gaussian(std::size_t n, std::size_t dim, std::uint32_t seed) {
    if(dim == 0) {
        throw std::invalid_argument("dimension must be > 0");
    }
    std::mt19937 rng(seed);
    std::normal_distribution<float> normal(0.0f, 1.0f);
    Dataset ds;
    ds.dim = dim;
    ds.ids.reserve(n);
    ds.flat.reserve(n * dim);
    for(std::size_t i = 0; i < n; ++i) {
        ds.ids.push_back(i);
        for(std::size_t j = 0; j < dim; ++j) {
            ds.flat.push_back(normal(rng));
        }
    }
    return ds;
}

Dataset generate_clustered(std::size_t n, std::size_t dim, std::size_t clusters,
                           float center_stddev, float noise_stddev, std::uint32_t seed) {
    if(dim == 0) {
        throw std::invalid_argument("dimension must be > 0");
    }
    if(clusters == 0) {
        throw std::invalid_argument("clusters must be > 0");
    }
    if(center_stddev <= 0.0f || noise_stddev <= 0.0f) {
        throw std::invalid_argument("stddevs must be > 0");
    }
    std::mt19937 rng(seed);
    std::normal_distribution<float> center_dist(0.0f, center_stddev);
    std::normal_distribution<float> noise_dist(0.0f, noise_stddev);
    std::uniform_int_distribution<std::uint32_t> pick(0, clusters - 1);
    Dataset ds;
    ds.dim = dim;
    ds.centers.reserve(clusters * dim);
    for(std::size_t i = 0; i < clusters; ++i) {
        for(std::size_t j = 0; j < dim; ++j) {
            ds.centers.push_back(center_dist(rng));
        }
    }
    ds.ids.reserve(n);
    ds.flat.reserve(n * dim);
    ds.labels.reserve(n);
    for(std::size_t i = 0; i < n; ++i) {
        auto label = pick(rng);
        ds.labels.push_back(label);
        ds.ids.push_back(i);
        for(std::size_t j = 0; j < dim; ++j) {
            ds.flat.push_back(ds.centers[label * dim + j] + noise_dist(rng));
        }
    }
    return ds;
}

}  // namespace vf