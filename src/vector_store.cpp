#include "vectorforge/vector_store.hpp"
#include <stdexcept>

namespace vf {

VectorStore::VectorStore(std::size_t dim) : dim_(dim) {}

std::size_t VectorStore::dimension() const {
    return dim_;
}

std::size_t VectorStore::size() const {
    return ids_.size();
}

bool VectorStore::add(std::uint64_t id, const std::vector<float>& vec) {
    if(vec.size() != dim_) {
        throw std::invalid_argument("dimension mismatch");
    }
    if(index_of_.find(id) != index_of_.end()) {
        return false;
    }
    std::size_t new_index = ids_.size();
    data_.insert(data_.end(), vec.begin(), vec.end());
    ids_.push_back(id);
    index_of_[id] = new_index;
    return true;
}

bool VectorStore::contains(std::uint64_t id) const {
    return index_of_.count(id) > 0;
}

const float* VectorStore::get(std::size_t index) const {
    return data_.data() + index * dim_;
}

std::uint64_t VectorStore::id_at(std::size_t index) const {
    return ids_.at(index);
}

const float* VectorStore::find(std::uint64_t id) const {
    auto it = index_of_.find(id);
    if (it == index_of_.end()) {
        return nullptr;
    }
    return get(it->second);
}

} 