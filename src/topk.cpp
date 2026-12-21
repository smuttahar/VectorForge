#include "vectorforge/topk.hpp"
#include <algorithm>

namespace vf {

TopK::TopK(std::size_t k) : k_(k) {}

void TopK::push(std::uint64_t id, float distance) {
    if (k_ == 0) {
        return;
    }
    if (heap_.size() < k_) {
        heap_.push({id, distance});
    } else if (distance < heap_.top().distance) {
        heap_.pop();
        heap_.push({id, distance});
    }

}

std::size_t TopK::size() const {
    return heap_.size();
}

std::vector<Neighbor> TopK::sorted() const {
    auto copy = heap_;
    std::vector<Neighbor> result;
    while (!copy.empty()) {
        result.push_back(copy.top());
        copy.pop();
    }
    std::reverse(result.begin(), result.end());
    return result;
}

}