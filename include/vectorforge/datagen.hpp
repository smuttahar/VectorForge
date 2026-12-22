#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vf {

struct Dataset {
    std::size_t dim = 0;
    std::vector<std::uint64_t> ids;      // 0 .. n-1
    std::vector<float> flat;             // n * dim values; vector i is flat[i*dim .. i*dim+dim-1]
    std::vector<float> centers;          // clustered only: clusters * dim values
    std::vector<std::uint32_t> labels;   // clustered only: labels[i] = cluster of vector i
};

// Every coordinate ~ N(0, 1). Same seed -> same data (on the same toolchain).
// Throws std::invalid_argument if dim == 0.
Dataset generate_gaussian(std::size_t n, std::size_t dim, std::uint32_t seed);

// `clusters` centers with coordinates ~ N(0, center_stddev^2). Each point is a uniformly
// chosen center plus noise ~ N(0, noise_stddev^2) per coordinate.
// Throws std::invalid_argument if dim == 0, clusters == 0, or a stddev is <= 0.
Dataset generate_clustered(std::size_t n, std::size_t dim, std::size_t clusters,
                           float center_stddev, float noise_stddev, std::uint32_t seed);

}  // namespace vf