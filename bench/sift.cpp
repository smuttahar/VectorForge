#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
#include "vectorforge/brute_force.hpp"
#include "vectorforge/eval.hpp"

using Clock = std::chrono::steady_clock;
static double seconds(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now() - t).count();
}

template <typename T>  // float (.fvecs) or int32 (.ivecs)
static std::vector<T> read_vecs(const std::string& path, std::size_t& dim) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::vector<T> out;
    std::int32_t d = 0;
    dim = 0;
    while (in.read(reinterpret_cast<char*>(&d), 4)) {
        if (d <= 0 || d > 4096 || (dim != 0 && static_cast<std::size_t>(d) != dim))
            throw std::runtime_error("bad row in " + path);
        dim = d;
        const std::size_t old = out.size();
        out.resize(old + dim);
        if (!in.read(reinterpret_cast<char*>(out.data() + old), dim * sizeof(T)))
            throw std::runtime_error("truncated file " + path);
    }
    if (out.empty()) throw std::runtime_error("empty file " + path);
    return out;
}

int main(int argc, char** argv) {
    try {
        const std::string dir = argc > 1 ? argv[1] : "C:/dev/sift";
        std::size_t dim = 0, qdim = 0, gtk = 0;
        auto base = read_vecs<float>(dir + "/sift_base.fvecs", dim);
        const auto queries = read_vecs<float>(dir + "/sift_query.fvecs", qdim);
        const auto truth = read_vecs<std::int32_t>(dir + "/sift_groundtruth.ivecs", gtk);
        if (qdim != dim || gtk < 10 || truth.size() / gtk != queries.size() / dim)
            throw std::runtime_error("files do not match each other");

        const std::size_t n = base.size() / dim;
        const std::size_t nq = std::min<std::size_t>(1000, queries.size() / dim);
        vf::VectorStore store(dim);
        {
            std::vector<std::uint64_t> ids(n);
            std::iota(ids.begin(), ids.end(), 0);
            store.add_bulk(ids, base);
        }
        std::vector<float>().swap(base);  // free the duplicate copy

        std::vector<std::vector<vf::Neighbor>> exact(nq);
        for (std::size_t q = 0; q < nq; ++q)
            for (std::size_t j = 0; j < 10; ++j)
                exact[q].push_back({static_cast<std::uint64_t>(truth[q * gtk + j]), 0.0f});

        // time brute force on 100 queries and check it against the ground truth
        const std::size_t nb = std::min<std::size_t>(100, nq);
        std::vector<std::vector<vf::Neighbor>> found(nb);
        auto t = Clock::now();
        for (std::size_t q = 0; q < nb; ++q)
            found[q] = vf::brute_force_search(store, &queries[q * dim], 10, vf::Metric::Euclidean);
        const double brute_ms = seconds(t) * 1000 / nb;
        double agree = 0;
        for (std::size_t q = 0; q < nb; ++q) agree += vf::recall_at_k(exact[q], found[q]);
        std::printf("n=%zu | brute force %.2f ms | agreement with ground truth %.4f\n",
                    n, brute_ms, agree / nb);

        std::ofstream csv("bench/sift_results.csv");
        csv << "nlist,nprobe,recall,ms,speedup,build_s\n";
        for (std::size_t nlist : {1000, 2000}) {
            vf::IVFParams p;
            p.nlist = nlist;
            p.train_size = 50 * nlist;
            t = Clock::now();
            const vf::IVFIndex index(store, vf::Metric::Euclidean, p);
            const double build = seconds(t);
            std::printf("nlist %zu built in %.1f s\n", nlist, build);
            for (std::size_t nprobe : {1, 2, 4, 8, 16, 32, 64}) {
                std::vector<std::vector<vf::Neighbor>> res(nq);
                t = Clock::now();
                for (std::size_t q = 0; q < nq; ++q)
                    res[q] = index.search(&queries[q * dim], 10, nprobe);
                const double ms = seconds(t) * 1000 / nq;
                double recall = 0;
                for (std::size_t q = 0; q < nq; ++q) recall += vf::recall_at_k(exact[q], res[q]);
                recall /= nq;
                std::printf("  nprobe %2zu  recall %.3f  %.3f ms  %.1fx\n",
                            nprobe, recall, ms, brute_ms / ms);
                csv << nlist << ',' << nprobe << ',' << recall << ',' << ms << ','
                    << brute_ms / ms << ',' << build << '\n';
            }
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}