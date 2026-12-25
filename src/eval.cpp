#include "vectorforge/eval.hpp"
#include "vectorforge/brute_force.hpp"
#include <chrono>
#include <set>
#include <stdexcept>

namespace vf {

double recall_at_k(const std::vector<Neighbor>& exact, const std::vector<Neighbor>& approx) {
    if (exact.empty()) return 1.0;
    std::set<std::size_t> approx_ids;
    for (const auto& n : approx) {
        approx_ids.insert(n.id);
    }
    std::size_t count = 0;
    for (const auto& n : exact) {
        if (approx_ids.count(n.id)) ++count;
    }
    return static_cast<double>(count) / static_cast<double>(exact.size());
}

EvalReport evaluate(const VectorStore& store, const IVFIndex& index, Metric metric,
                    const std::vector<float>& queries, std::size_t k,
                    const std::vector<std::size_t>& nprobes) {
    const std::size_t dim = store.dimension();
    if (queries.empty() || queries.size() % dim != 0) {
        throw std::invalid_argument("evaluate: invalid queries");
    }

    const std::size_t nq = queries.size() / dim;

    // 1. Untimed warm-up
    (void)brute_force_search(store, queries.data(), k, metric);

    // 2. Timed brute-force baseline
    std::vector<std::vector<Neighbor>> exact(nq);
    auto t0 = std::chrono::steady_clock::now();
    for (std::size_t q = 0; q < nq; ++q) {
        exact[q] = brute_force_search(store, queries.data() + q * dim, k, metric);
    }
    const double brute_total_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const double brute_ms = brute_total_ms / static_cast<double>(nq);

    // 3. Timed IVF search + post-timer recall evaluation
    EvalReport report;
    report.brute_ms = brute_ms;
    report.rows.reserve(nprobes.size());

    std::vector<std::vector<Neighbor>> approx(nq);
    for (std::size_t nprobe : nprobes) {
        auto iter_t0 = std::chrono::steady_clock::now();
        for (std::size_t q = 0; q < nq; ++q) {
            approx[q] = index.search(queries.data() + q * dim, k, nprobe);
        }
        const double total_ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - iter_t0)
                .count();
        const double avg_ms = total_ms / static_cast<double>(nq);

        double recall_sum = 0.0;
        for (std::size_t q = 0; q < nq; ++q) {
            recall_sum += recall_at_k(exact[q], approx[q]);
        }
        const double recall = recall_sum / static_cast<double>(nq);
        const double speedup = (avg_ms > 0.0) ? (brute_ms / avg_ms) : 0.0;

        report.rows.push_back({nprobe, recall, avg_ms, speedup});
    }

    return report;
}

}  // namespace vf
