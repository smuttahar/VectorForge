#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vf {

struct KMeansOptions {
    std::size_t max_iterations = 25;
    std::uint32_t seed = 1;
    std::size_t threads = 0;  // 0 means all hardware threads
    bool plus_plus = true;   // true: k-means++ init, false: k random data points
};

struct KMeansResult {
    std::size_t k = 0;
    std::size_t dim = 0;
    std::vector<float> centroids;            // k * dim values
    std::vector<std::uint32_t> assignments;  // one per point: index of its centroid
    std::size_t iterations = 0;              // update+assign rounds performed
    double inertia = 0.0;                    // sum of squared distances to assigned centroids
    bool converged = false;                  // true if assignments stopped changing
};

// Index of the centroid nearest to `point` (squared Euclidean distance).
// Ties go to the lowest index. If out_dist2 is not null, receives that squared distance.
std::size_t nearest_centroid(const float* point, const float* centroids,
                             std::size_t k, std::size_t dim, float* out_dist2 = nullptr);

// Lloyd's algorithm. `data` holds n points of `dim` floats each, contiguous.
// Throws std::invalid_argument if n == 0, dim == 0, k == 0 or k > n.
KMeansResult kmeans(const float* data, std::size_t n, std::size_t dim, std::size_t k,
                    const KMeansOptions& options = KMeansOptions());

}  // namespace vf