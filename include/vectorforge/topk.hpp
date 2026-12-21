#pragma once
#include <cstddef>
#include <cstdint>
#include <queue>
#include <vector>

namespace vf {

struct Neighbor {
    std::uint64_t id;
    float distance;
};

// Keeps the k neighbors with the smallest distances.
class TopK {
public:
    explicit TopK(std::size_t k);

    void push(std::uint64_t id, float distance);
    std::size_t size() const;

    // Returns the stored neighbors sorted by distance, smallest first.
    std::vector<Neighbor> sorted() const;

private:
    struct Compare {
        bool operator()(const Neighbor& a, const Neighbor& b) const {
            return a.distance < b.distance;  // max-heap: largest distance on top
        }
    };

    std::size_t k_;
    std::priority_queue<Neighbor, std::vector<Neighbor>, Compare> heap_;
};

}  // namespace vf