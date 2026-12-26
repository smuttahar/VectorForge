#include <algorithm>
#include <cctype>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "vectorforge/datagen.hpp"
#include <cstdint>
#include "vectorforge/brute_force.hpp"
#include "vectorforge/text_io.hpp"
#include "vectorforge/index_io.hpp"
#include <stdexcept>

static void usage() {
    std::cout <<
        "VectorForge\n"
        "Usage:\n"
        "  vectorforge info   <file>\n"
        "  vectorforge search <file> <metric> <k> <query>\n"
        "  vectorforge build  <data> <metric> <nlist> <out.idx>\n"
        "  vectorforge query  <index.idx> <k> <nprobe> <query>\n"
        "  vectorforge generate gaussian  <n> <dim> <seed> <out>\n"
        "  vectorforge generate clustered <n> <dim> <clusters> <center_sd> <noise_sd> <seed> <out>\n"
        "\n"
        "  metric: cosine | euclidean | dot\n"
        "  query : comma-separated numbers, e.g. \"0.5,1,2\"  (use quotes in PowerShell)\n"
        "          or id=<N> to use a stored vector as the query\n"
        "  <file>: lines of '<id> <v1> ... <vD>'; '#' starts a comment\n";
}

static bool parse_metric(std::string s, vf::Metric& m) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (s == "cosine") { m = vf::Metric::Cosine; return true; }
    if (s == "euclidean") { m = vf::Metric::Euclidean; return true; }
    if (s == "dot") { m = vf::Metric::DotProduct; return true; }
    return false;
}

static bool parse_floats(const std::string& s, std::vector<float>& out) {
    std::stringstream ss(s);
    std::string tok;
    try {
        while (std::getline(ss, tok, ',')) {
            std::size_t used = 0;
            out.push_back(std::stof(tok, &used));
            if (used != tok.size()) return false;
        }
    } catch (const std::exception&) {
        return false;
    }
    return !out.empty();
}
static std::size_t parse_positive(const std::string& s, const char* name) {
    long long v = -1;
    std::size_t used = 0;
    try { v = std::stoll(s, &used); } catch (const std::exception&) {}
    if (v <= 0 || used != s.size())
        throw std::invalid_argument(std::string(name) + " must be a positive integer");
    return static_cast<std::size_t>(v);
}

static std::vector<float> read_query(const std::string& q, const vf::VectorStore& store) {
    if (q.rfind("id=", 0) == 0) {
        const float* p = store.find(std::stoull(q.substr(3)));
        if (!p) throw std::invalid_argument("query id not found");
        return std::vector<float>(p, p + store.dimension());
    }
    std::vector<float> out;
    if (!parse_floats(q, out)) throw std::invalid_argument("could not parse query '" + q + "'");
    return out;
}

int main(int argc, char** argv) {
    try {
        std::string cmd = argc > 1 ? argv[1] : "";

        if (cmd == "info" && argc == 3) {
            vf::VectorStore store = vf::load_text(argv[2]);
            std::cout << "vectors: " << store.size() << "\n"
                      << "dimension: " << store.dimension() << "\n";
            return 0;
        }

        if (cmd == "search" && argc == 6) {
            vf::VectorStore store = vf::load_text(argv[2]);

            vf::Metric metric;
            if (!parse_metric(argv[3], metric)) {
                std::cerr << "error: unknown metric '" << argv[3] << "'\n";
                return 1;
            }

            const std::size_t k = parse_positive(argv[4], "k");
            const auto query = read_query(argv[5], store);
            const auto results = vf::brute_force_search(store, query, k, metric);

            std::cout << std::fixed << std::setprecision(4);
            for (std::size_t i = 0; i < results.size(); ++i) {
                std::cout << (i + 1) << ". id=" << results[i].id
                          << "  distance=" << results[i].distance << "\n";
            }
            return 0;
        }

        if (cmd == "generate" && argc >= 3) {
            std::string kind = argv[2];
            if (kind == "gaussian" && argc == 7) {
                std::size_t n = std::stoull(argv[3]);
                std::size_t dim = std::stoull(argv[4]);
                std::uint32_t seed = static_cast<std::uint32_t>(std::stoul(argv[5]));
                vf::Dataset ds = vf::generate_gaussian(n, dim, seed);
                vf::save_text(argv[6], ds.ids, ds.flat, ds.dim);
                std::cout << "wrote " << n << " vectors (dim " << dim << ") to " << argv[6] << "\n";
                return 0;
            }
            if (kind == "clustered" && argc == 10) {
                std::size_t n = std::stoull(argv[3]);
                std::size_t dim = std::stoull(argv[4]);
                std::size_t clusters = std::stoull(argv[5]);
                float center_sd = std::stof(argv[6]);
                float noise_sd = std::stof(argv[7]);
                std::uint32_t seed = static_cast<std::uint32_t>(std::stoul(argv[8]));
                vf::Dataset ds = vf::generate_clustered(n, dim, clusters, center_sd, noise_sd, seed);
                vf::save_text(argv[9], ds.ids, ds.flat, ds.dim);
                std::cout << "wrote " << n << " vectors (dim " << dim << ", " << clusters
                          << " clusters) to " << argv[9] << "\n";
                return 0;
            }
        }
        if (cmd == "build" && argc == 6) {
            vf::VectorStore store = vf::load_text(argv[2]);
            vf::Metric metric;
            if (!parse_metric(argv[3], metric)) throw std::invalid_argument("unknown metric");
            vf::IVFParams p;
            p.nlist = parse_positive(argv[4], "nlist");
            vf::IVFIndex index(store, metric, p);
            vf::save_index(argv[5], index);
            std::cout << "indexed " << store.size() << " vectors into " << p.nlist
                      << " lists -> " << argv[5] << "\n";
            return 0;
        }

        if (cmd == "query" && argc == 6) {
            vf::LoadedIndex loaded = vf::load_index(argv[2]);
            const std::size_t k = parse_positive(argv[3], "k");
            const std::size_t nprobe = parse_positive(argv[4], "nprobe");
            const auto query = read_query(argv[5], *loaded.store);
            const auto results = loaded.index->search(query, k, nprobe);
            std::cout << std::fixed << std::setprecision(4);
            for (std::size_t i = 0; i < results.size(); ++i)
                std::cout << (i + 1) << ". id=" << results[i].id
                          << "  distance=" << results[i].distance << "\n";
            return 0;
        }

        usage();
        return cmd.empty() ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}