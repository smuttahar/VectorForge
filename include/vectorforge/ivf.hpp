#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include "vectorforge/metrics.hpp"
#include "vectorforge/topk.hpp"
#include "vectorforge/vector_store.hpp"

namespace vf {

struct IVFParams {
    std::size_t nlist = 100;
    std::size_t train_size = 20000;
    std::size_t max_iterations = 20;
    std::uint32_t seed = 1;
    std::size_t threads = 0;  // 0 means all hardware threads
};

// The index refers to `store`: the store must outlive it, and vectors added
// after construction are not indexed.
class IVFIndex {
public:
    // Throws std::invalid_argument if nlist == 0 or nlist > store.size().
    IVFIndex(const VectorStore& store, Metric metric, const IVFParams& params);

    // Throws std::invalid_argument if nprobe == 0. nprobe > nlist is clamped.
    std::vector<Neighbor> search(const float* query, std::size_t k, std::size_t nprobe) const;
    // Also throws if query.size() != the store's dimension.
    std::vector<Neighbor> search(const std::vector<float>& query, std::size_t k,
                                 std::size_t nprobe) const;

    std::size_t nlist() const { return lists_.size(); }
    const std::vector<std::size_t>& list(std::size_t c) const { return lists_.at(c); }
    const std::vector<float>& centroids() const { return centroids_; }

    // Rebuilds from saved parts. Throws std::invalid_argument unless centroids has
    // lists.size()*dim floats and every store index is in exactly one list.
    IVFIndex(const VectorStore& store, Metric metric, std::vector<float> centroids,
             std::vector<std::vector<std::size_t>> lists);
    Metric metric() const { return metric_; }
    const VectorStore& store() const { return store_; }
    std::size_t candidates(const float* query, std::size_t nprobe) const;  // vectors scanned
    std::size_t memory_bytes() const;   // centroids + lists, not the store

        // queries holds vectors back to back
    std::vector<std::vector<Neighbor>> search_batch(const std::vector<float>& queries,
        std::size_t k, std::size_t nprobe, std::size_t threads = 0) const;
private:
    const VectorStore& store_;
    Metric metric_;
    std::vector<float> centroids_;                 // nlist * dim
    std::vector<std::vector<std::size_t>> lists_;  // internal indexes per centroid
    std::vector<std::size_t> probe_order(const float* query, std::size_t nprobe) const;
};

}  // namespace vf