#include "vectorforge/index_io.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
#include <utility>

namespace vf {
namespace {
template <typename T>
void write_array(std::ofstream& out, const T* p, std::size_t count) {
    out.write(reinterpret_cast<const char*>(p), count * sizeof(T));
}

template <typename T>
void read_array(std::ifstream& in, T* p, std::size_t count) {
    in.read(reinterpret_cast<char*>(p), count * sizeof(T));
    if (!in) throw std::runtime_error("index file is truncated");
}
}  // namespace

void save_index(const std::string& path, const IVFIndex& index) {
    const VectorStore& store = index.store();
    const auto& centroids = index.centroids();

    std::size_t total_listed = 0;
    for (std::size_t c = 0; c < index.nlist(); ++c) {
        total_listed += index.list(c).size();
    }
    if (total_listed != store.size()) {
        throw std::runtime_error("save_index: inverted list count does not match store size");
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("save_index: failed to open file for writing");
    }

    const char magic[4] = {'V', 'F', 'I', 'X'};
    const std::uint32_t version = 1;
    const std::uint32_t metric = static_cast<std::uint32_t>(index.metric());
    const std::uint64_t dim = static_cast<std::uint64_t>(store.dimension());
    const std::uint64_t n = static_cast<std::uint64_t>(store.size());
    const std::uint64_t nlist = static_cast<std::uint64_t>(index.nlist());

    write_array(out, magic, 4);
    write_array(out, &version, 1);
    write_array(out, &metric, 1);
    write_array(out, &dim, 1);
    write_array(out, &n, 1);
    write_array(out, &nlist, 1);

    for (std::size_t i = 0; i < store.size(); ++i) {
        std::uint64_t id = static_cast<std::uint64_t>(store.id_at(i));
        write_array(out, &id, 1);
    }

    for (std::size_t i = 0; i < store.size(); ++i) {
        write_array(out, store.get(i), store.dimension());
    }

    if (!centroids.empty()) {
        write_array(out, centroids.data(), centroids.size());
    }

    for (std::size_t c = 0; c < index.nlist(); ++c) {
        const auto& list = index.list(c);
        std::uint64_t len = static_cast<std::uint64_t>(list.size());
        write_array(out, &len, 1);
        for (std::size_t idx : list) {
            std::uint64_t entry = static_cast<std::uint64_t>(idx);
            write_array(out, &entry, 1);
        }
    }

    out.flush();
    if (!out) {
        throw std::runtime_error("save_index: failed while writing index file");
    }
}

LoadedIndex load_index(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("load_index: failed to open file for reading");
    }

    in.seekg(0, std::ios::end);
    const std::streamoff end_pos = in.tellg();
    if (end_pos < 0) {
        throw std::runtime_error("load_index: failed to determine file size");
    }
    const std::uint64_t file_size = static_cast<std::uint64_t>(end_pos);
    in.seekg(0, std::ios::beg);

    char magic[4];
    read_array(in, magic, 4);
    if (std::memcmp(magic, "VFIX", 4) != 0) {
        throw std::runtime_error("load_index: invalid magic header");
    }

    std::uint32_t version = 0;
    std::uint32_t metric = 0;
    read_array(in, &version, 1);
    read_array(in, &metric, 1);
    if (version != 1) {
        throw std::runtime_error("load_index: unsupported version");
    }
    if (metric > 2) {
        throw std::runtime_error("load_index: invalid metric");
    }

    std::uint64_t dim = 0;
    std::uint64_t n = 0;
    std::uint64_t nlist = 0;
    read_array(in, &dim, 1);
    read_array(in, &n, 1);
    read_array(in, &nlist, 1);

    if (dim == 0 || nlist == 0 || nlist > n ||
        n > file_size / 8 || dim > file_size / 4 ||
        n > file_size / 4 / dim || nlist > file_size / 4 / dim) {
        throw std::runtime_error("load_index: invalid header dimensions or counts");
    }

    std::vector<std::uint64_t> ids(static_cast<std::size_t>(n));
    if (n > 0) {
        read_array(in, ids.data(), static_cast<std::size_t>(n));
    }

    std::vector<float> flat(static_cast<std::size_t>(n * dim));
    if (!flat.empty()) {
        read_array(in, flat.data(), flat.size());
    }

    std::vector<float> centroids(static_cast<std::size_t>(nlist * dim));
    if (!centroids.empty()) {
        read_array(in, centroids.data(), centroids.size());
    }

    std::vector<std::vector<std::size_t>> lists(static_cast<std::size_t>(nlist));
    for (std::size_t c = 0; c < static_cast<std::size_t>(nlist); ++c) {
        std::uint64_t len = 0;
        read_array(in, &len, 1);
        if (len > n) {
            throw std::runtime_error("load_index: list length exceeds n");
        }
        lists[c].resize(static_cast<std::size_t>(len));
        for (std::size_t j = 0; j < static_cast<std::size_t>(len); ++j) {
            std::uint64_t entry = 0;
            read_array(in, &entry, 1);
            if (entry >= n) {
                throw std::runtime_error("load_index: list entry out of range");
            }
            lists[c][j] = static_cast<std::size_t>(entry);
        }
    }

    if (in.peek() != std::ifstream::traits_type::eof()) {
        throw std::runtime_error("load_index: unexpected trailing bytes");
    }

    auto store = std::make_unique<VectorStore>(static_cast<std::size_t>(dim));
    store->add_bulk(ids, flat);

        auto index = std::make_unique<IVFIndex>(
        *store, static_cast<Metric>(metric), std::move(centroids), std::move(lists));

    return LoadedIndex{std::move(store), std::move(index)};
}
}  // namespace vf
