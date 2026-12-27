#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "vectorforge/datagen.hpp"
#include "vectorforge/eval.hpp"

int main() {
    std::ofstream csv("bench/results.csv");
    if (!csv) { std::cerr << "cannot write bench/results.csv\n"; return 1; }
    csv << "kind,n,dim,nlist,nprobe,recall,ms,brute_ms,speedup,scanned,build_s,vector_mb,index_mb\n";
    const std::size_t dim = 128, nq = 200;

    for (std::size_t n : {1000, 10000, 100000}) {
        for (const std::string kind : {"clustered", "gaussian"}) {
            vf::Dataset d = kind == "gaussian"
                ? vf::generate_gaussian(n + nq, dim, 42)
                : vf::generate_clustered(n + nq, dim, 100, 1.0f, 1.0f, 42);
            vf::VectorStore store(dim);
            store.add_bulk({d.ids.begin(), d.ids.begin() + n},
                           {d.flat.begin(), d.flat.begin() + n * dim});
            const std::vector<float> queries(d.flat.begin() + n * dim, d.flat.end());

            const std::size_t root = std::lround(std::sqrt(static_cast<double>(n)));
            std::vector<std::size_t> nlists{root};
            if (n == 100000) nlists = {100, root, 1000};

            for (std::size_t nlist : nlists) {
                vf::IVFParams p;
                p.nlist = nlist;
                const auto t0 = std::chrono::steady_clock::now();
                const vf::IVFIndex index(store, vf::Metric::Euclidean, p);
                const double build =
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                const auto report = vf::evaluate(store, index, vf::Metric::Euclidean, queries,
                                                 10, {1, 2, 4, 8, 16, 32});
                for (const auto& row : report.rows) {
                    double scanned = 0;
                    for (std::size_t q = 0; q < nq; ++q)
                        scanned += index.candidates(&queries[q * dim], row.nprobe);
                    csv << kind << ',' << n << ',' << dim << ',' << nlist << ',' << row.nprobe
                        << ',' << row.recall << ',' << row.avg_ms << ',' << report.brute_ms
                        << ',' << row.speedup << ',' << scanned / (nq * n) << ',' << build
                        << ',' << n * (dim * 4 + 8) / 1e6 << ',' << index.memory_bytes() / 1e6
                        << '\n';
                }
                std::cout << "done " << kind << " n=" << n << " nlist=" << nlist << std::endl;
            }
        }
    }
}