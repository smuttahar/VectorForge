#pragma once
#include <cstddef>
#include <vector>
#include "vectorforge/ivf.hpp"

namespace vf {

struct EvalRow { std::size_t nprobe; double recall; double avg_ms; double speedup; };
struct EvalReport { double brute_ms = 0.0; std::vector<EvalRow> rows; };

// |exact ∩ approx| / exact.size(). Returns 1.0 if exact is empty.
double recall_at_k(const std::vector<Neighbor>& exact, const std::vector<Neighbor>& approx);

// `queries` holds nq vectors back to back. `metric` must be the one the index was built with.
EvalReport evaluate(const VectorStore& store, const IVFIndex& index, Metric metric,
                    const std::vector<float>& queries, std::size_t k,
                    const std::vector<std::size_t>& nprobes);

}  // namespace vf