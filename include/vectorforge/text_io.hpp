#pragma once
#include <string>
#include "vectorforge/vector_store.hpp"
#include <cstdint>
#include <vector>

namespace vf {

// File format: one vector per line:  <id> <v1> <v2> ... <vD>
// Blank lines and lines starting with '#' are ignored.
// The dimension is taken from the first data line; every later line must match.
// Throws std::runtime_error (message includes the line number) on malformed input
// or if the file cannot be opened, and std::invalid_argument on duplicate ids.
VectorStore load_text(const std::string& path);

// Writes the format load_text reads: "<id> <v1> ... <vD>" per line.
// Floats are written with enough digits to round-trip exactly.
// Throws std::invalid_argument if flat.size() != ids.size() * dim,
// and std::runtime_error if the file cannot be opened.
void save_text(const std::string& path,
               const std::vector<std::uint64_t>& ids,
               const std::vector<float>& flat,
               std::size_t dim);

}  // namespace vf