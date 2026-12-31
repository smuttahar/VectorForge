#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <vector>
#include "vectorforge/datagen.hpp"
#include "vectorforge/ivf.hpp"

using Clock = std::chrono::steady_clock;
static double seconds(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now() - t).count();
}

int main() {
    const std::size_t n = 100000, dim = 128, nq = 10000;
    const vf::Dataset d = vf::generate_clustered(n + nq, dim, 100, 1.0f, 1.0f, 42);
    vf::VectorStore store(dim);
    store.add_bulk({d.ids.begin(), d.ids.begin() + n},
                   {d.flat.begin(), d.flat.begin() + n * dim});
    const std::vector<float> queries(d.flat.begin() + n * dim, d.flat.end());

    std::ofstream csv("bench/threads.csv");
    csv << "threads,build_s,build_speedup,qps,qps_speedup\n";
    double build1 = 0, qps1 = 0;

    for (std::size_t threads : {1, 2, 4, 6, 8, 12}) {
        vf::IVFParams p;
        p.nlist = 316;
        p.threads = threads;
        auto t = Clock::now();
        const vf::IVFIndex index(store, vf::Metric::Euclidean, p);
        const double build = seconds(t);

        double best = 1e30;  // best of 3 runs
        for (int run = 0; run < 3; ++run) {
            t = Clock::now();
            index.search_batch(queries, 10, 4, threads);
            best = std::min(best, seconds(t));
        }
        const double qps = nq / best;
        if (threads == 1) { build1 = build; qps1 = qps; }
        std::printf("%2zu threads | build %.2f s (%.1fx) | %.0f queries/s (%.1fx)\n",
                    threads, build, build1 / build, qps, qps / qps1);
        csv << threads << ',' << build << ',' << build1 / build << ','
            << qps << ',' << qps / qps1 << '\n';
    }
}