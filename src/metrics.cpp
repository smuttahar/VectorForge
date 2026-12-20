#include "vectorforge/metrics.hpp"
#include <cmath>

namespace vf {
// implement the six functions here
    float dot_product(const float* a, const float* b, std::size_t dim) {
        float result = 0.0f;
        for (std::size_t i = 0; i < dim; ++i) {
            result += a[i] * b[i];
        }
        return result;
    }
    float norm(const float* a, std::size_t dim) {
        return std::sqrt(dot_product(a, a, dim));
    }
    float euclidean_distance_squared(const float* a, const float* b, std::size_t dim) {
        float result = 0.0f;
        for (std::size_t i = 0; i < dim; ++i) {
            float diff = a[i] - b[i];
            result += diff * diff;
        }
        return result;
    }
    float euclidean_distance(const float* a, const float* b, std::size_t dim) {
        return std::sqrt(euclidean_distance_squared(a, b, dim));
    }
    float cosine_similarity(const float* a, const float* b, std::size_t dim) {
        float dot = dot_product(a, b, dim);
        float norm_a = norm(a, dim);
        float norm_b = norm(b, dim);
        if (norm_a == 0.0f || norm_b == 0.0f) {
            return 0.0f; 
        }
        return dot / (norm_a * norm_b);
    }
    float distance(Metric m, const float* a, const float* b, std::size_t dim) {
        switch (m) {
            case Metric::Cosine:
                return 1.0f - cosine_similarity(a, b, dim);
            case Metric::Euclidean:
                return euclidean_distance_squared(a, b, dim);
            case Metric::DotProduct:
                return -dot_product(a, b, dim);
        }
        return 0.0f;
    }
}  // namespace vf