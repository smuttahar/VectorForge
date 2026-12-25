#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
#include "vectorforge/datagen.hpp"
#include "vectorforge/eval.hpp"

int main(int argc, char** argv) {
    if (argc != 5) {
        std::puts("usage: eval_ivf <clustered|gaussian> <n> <dim> <nlist>");
        return 1;
    }
    const std::string kind = argv[1];
    const std::size_t n = std::stoull(argv[2]), dim = std::stoull(argv[3]), nq = 200;
    vf::IVFParams p;
    p.nlist = std::stoull(argv[4]);

    vf::Dataset d = kind == "gaussian" ? vf::generate_gaussian(n + nq, dim, 42)
                                       : vf::generate_clustered(n + nq, dim, 100, 1.0f, 1.0f, 42);
    std::vector<std::uint64_t> ids(d.ids.begin(), d.ids.begin() + n);
    std::vector<float> base(d.flat.begin(), d.flat.begin() + n * dim);
    std::vector<float> queries(d.flat.begin() + n * dim, d.flat.end());
    vf::VectorStore store(dim);
    store.add_bulk(ids, base);

    auto t0 = std::chrono::steady_clock::now();
    vf::IVFIndex index(store, vf::Metric::Euclidean, p);
    const double build = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    auto r = vf::evaluate(store, index, vf::Metric::Euclidean, queries, 10, {1, 2, 4, 8, 16, 32});
    std::printf("build %.2f s | brute force %.3f ms/query\n", build, r.brute_ms);
    std::printf("nprobe  recall@10  ms/query  speedup\n");
    for (const auto& row : r.rows)
        std::printf("%6zu  %9.3f  %8.3f  %6.1fx\n", row.nprobe, row.recall, row.avg_ms, row.speedup);
}