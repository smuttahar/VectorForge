#pragma once
#include <cstddef>

namespace vf {

enum class Metric { Cosine, Euclidean, DotProduct };

float dot_product(const float* a, const float* b, std::size_t dim);
float norm(const float* a, std::size_t dim);
float euclidean_distance_squared(const float* a, const float* b, std::size_t dim);
float euclidean_distance(const float* a, const float* b, std::size_t dim);
float cosine_similarity(const float* a, const float* b, std::size_t dim);

// Smaller is always closer: Cosine -> 1 - similarity,
// Euclidean -> squared distance, DotProduct -> -dot
float distance(Metric m, const float* a, const float* b, std::size_t dim);

}  // namespace vf