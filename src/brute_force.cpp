#include "vectorforge/brute_force.hpp"
#include <stdexcept>

namespace vf {

std::vector<Neighbor> brute_force_search(const VectorStore& store,
                                         const float* query,
                                         std::size_t k,
                                         Metric metric) {   
    const std::size_t dim = store.dimension();
    const std::size_t n = store.size();
    TopK top(k);
    for (std::size_t i = 0; i < n; ++i) {
        top.push(store.id_at(i), distance(metric, query, store.get(i), dim));
    }
    return top.sorted();
}

std::vector<Neighbor> brute_force_search(const VectorStore& store,
                                         const std::vector<float>& query,
                                         std::size_t k,
                                         Metric metric) {
    if (query.size() != store.dimension()) {
        throw std::invalid_argument("query dimension mismatch");
    }
    return brute_force_search(store, query.data(), k, metric);
}

}  // namespace vf