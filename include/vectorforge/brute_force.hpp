#pragma once
#include <cstddef>
#include <vector>
#include "vectorforge/metrics.hpp"
#include "vectorforge/topk.hpp"
#include "vectorforge/vector_store.hpp"

namespace vf {

// Exact k-nearest-neighbour search. Returns up to k neighbours sorted by
// distance, smallest (closest) first. `query` must have store.dimension() floats.
// The distance field uses the "smaller is closer" convention of vf::distance.
std::vector<Neighbor> brute_force_search(const VectorStore& store,
                                         const float* query,
                                         std::size_t k,
                                         Metric metric);

// Same, but checks the query length.
// Throws std::invalid_argument if query.size() != store.dimension().
std::vector<Neighbor> brute_force_search(const VectorStore& store,
                                         const std::vector<float>& query,
                                         std::size_t k,
                                         Metric metric);

}  // namespace vf