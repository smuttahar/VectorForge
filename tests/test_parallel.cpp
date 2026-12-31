#include <iostream>
#include <vector>
#include "vectorforge/datagen.hpp"
#include "vectorforge/ivf.hpp"
#include "vectorforge/parallel.hpp"
using namespace vf;

static int failures = 0;
static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}

int main() {
    for (std::size_t n : {0, 1, 7, 1000})
        for (std::size_t t : {0, 1, 3, 12, 50}) {
            std::vector<int> seen(n, 0);
            parallel_for(n, t, [&](std::size_t b, std::size_t e) {
                for (std::size_t i = b; i < e; ++i) ++seen[i];
            });
            bool once = true;
            for (int x : seen) once = once && x == 1;
            check(once, "each index visited exactly once");
        }

    Dataset d = generate_clustered(3000, 16, 10, 5.0f, 1.0f, 4);
    VectorStore s(16);
    s.add_bulk(d.ids, d.flat);
    IVFParams one, many;
    one.nlist = many.nlist = 30;
    one.threads = 1;
    many.threads = 7;
    IVFIndex a(s, Metric::Euclidean, one), b(s, Metric::Euclidean, many);
    bool same = a.centroids() == b.centroids();
    for (std::size_t c = 0; c < 30; ++c) same = same && a.list(c) == b.list(c);
    check(same, "build is identical for any thread count");

    const std::vector<float> q = generate_gaussian(100, 16, 8).flat;
    const auto batch = a.search_batch(q, 5, 4, 6);
    bool match = batch.size() == 100;
    for (std::size_t i = 0; match && i < 100; ++i) {
        const auto r = a.search(&q[i * 16], 5, 4);
        match = r.size() == batch[i].size();
        for (std::size_t j = 0; match && j < r.size(); ++j) match = r[j].id == batch[i][j].id;
    }
    check(match, "batch equals single searches");

    bool threw = false;
    try { a.search_batch(q, 5, 0); } catch (const std::exception&) { threw = true; }
    check(threw, "nprobe = 0 throws before threads start");

    if (failures == 0) std::cout << "All parallel tests passed\n";
    return failures;
}