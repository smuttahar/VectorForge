#pragma once
#include <memory>
#include <string>
#include "vectorforge/ivf.hpp"

namespace vf {

struct LoadedIndex {
    std::unique_ptr<VectorStore> store;  // declared first, so destroyed last
    std::unique_ptr<IVFIndex> index;
};

void save_index(const std::string& path, const IVFIndex& index);
LoadedIndex load_index(const std::string& path);

}  // namespace vf