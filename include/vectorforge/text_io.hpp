#pragma once
#include <string>
#include "vectorforge/vector_store.hpp"

namespace vf {

// File format: one vector per line:  <id> <v1> <v2> ... <vD>
// Blank lines and lines starting with '#' are ignored.
// The dimension is taken from the first data line; every later line must match.
// Throws std::runtime_error (message includes the line number) on malformed input
// or if the file cannot be opened, and std::invalid_argument on duplicate ids.
VectorStore load_text(const std::string& path);

}  // namespace vf