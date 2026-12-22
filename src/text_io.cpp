#include "vectorforge/text_io.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace vf {

VectorStore load_text(const std::string& path) {
    std::ifstream file(path);
    // if the file did not open -> throw std::runtime_error("cannot open file: " + path)
    if (!file.is_open()) {
        throw std::runtime_error("cannot open file: " + path);
    }

    std::vector<std::uint64_t> ids;
    std::vector<float> flat;
    std::size_t dim = 0;
    std::size_t line_no = 0;
    std::string line;

    while (std::getline(file, line)) {
        ++line_no;
        if (line.empty() || line.find_first_not_of(" \t") == std::string::npos || line[0] == '#') {
            continue;  // skip blank lines and comments
        }
        std::istringstream iss(line);
        std::uint64_t id;
        if (!(iss >> id)) {
            throw std::runtime_error("line " + std::to_string(line_no) + ": invalid id");
        }
        std::vector<float> row;
        float x;
        while (iss >> x) {
            row.push_back(x);
        }
        if (!iss.eof()) {
            throw std::runtime_error("line " + std::to_string(line_no) + ": invalid value");
        }
        if (row.empty()) {
            throw std::runtime_error("line " + std::to_string(line_no) + ": no values");
        }
        if (dim == 0) {
            dim = row.size();
        } else if (row.size() != dim) {
            throw std::runtime_error("line " + std::to_string(line_no) + ": dimension mismatch: expected " + std::to_string(dim) + ", got " + std::to_string(row.size()));
        }
        ids.push_back(id);
        flat.insert(flat.end(), row.begin(), row.end());
        
    }
    if (ids.empty()) {
        throw std::runtime_error("no vectors in file");
    }
    VectorStore store(dim);
    store.add_bulk(ids, flat);
    return store;
}

}  // namespace vf