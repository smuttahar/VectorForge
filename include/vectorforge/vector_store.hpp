#pragma once
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace vf {

class VectorStore {
public:
    explicit VectorStore(std::size_t dim);

    std::size_t dimension() const;
    std::size_t size() const;

    // Adds a vector under a unique id.
    // Returns false if the id already exists.
    // Throws std::invalid_argument if vec.size() != dimension().
    
    bool add(std::uint64_t id, const std::vector<float>& vec);
    
    // Adds many vectors at once. ids[i] belongs to flat[i*dim .. i*dim+dim-1].
    // All-or-nothing: if anything is invalid, nothing is added.
    // Throws std::invalid_argument if flat.size() != ids.size() * dimension(),
    // if an id already exists in the store, or if an id repeats within the batch.
    void add_bulk(const std::vector<std::uint64_t>& ids, const std::vector<float>& flat);

    bool contains(std::uint64_t id) const;

    // Access by internal index (0 .. size()-1).
    const float* get(std::size_t index) const;
    std::uint64_t id_at(std::size_t index) const;

    // Access by id. Returns nullptr if the id does not exist.
    const float* find(std::uint64_t id) const;

private:
    std::size_t dim_;
    std::vector<float> data_;                               // all vectors, flat
    std::vector<std::uint64_t> ids_;                        // ids_[i] = id of vector i
    std::unordered_map<std::uint64_t, std::size_t> index_of_;  // id -> index
};

}  // namespace vf