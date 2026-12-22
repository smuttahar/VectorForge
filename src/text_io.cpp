#include "vectorforge/text_io.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <limits>
#include <iomanip>

namespace vf {

VectorStore load_text(const std::string& path) {
    std::ifstream file(path);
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
void save_text(const std::string& path, const std::vector<std::uint64_t>& ids,
               const std::vector<float>& flat, std::size_t dim) {
    if (flat.size() != ids.size() * dim) {
        throw std::invalid_argument("flat vector size does not match ids count and dimension");
    }
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("cannot open file: " + path);
    }
    out << std::setprecision(std::numeric_limits<float>::max_digits10);
    for (std::size_t i = 0; i < ids.size(); ++i) {
        out << ids[i];
        for (std::size_t j = 0; j < dim; ++j) {
            out << ' ' << flat[i * dim + j];
        }
        out << '\n';
    }
    if (!out) {
        throw std::runtime_error("error writing to file: " + path);
    }
}

}  // namespace vf