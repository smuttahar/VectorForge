#include "vectorforge/brute_force.hpp"
#include "vectorforge/datagen.hpp"
#include "vectorforge/ivf.hpp"
#include "vectorforge/kmeans.hpp"
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>

using namespace vf;

static int failures = 0;
static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}
template <typename Fn>
static bool throws(Fn fn) {
    try { fn(); } catch (const std::exception&) { return true; }
    return false;
}

// number of exact neighbours that the approximate result found
static std::size_t hits(const std::vector<Neighbor>& exact, const std::vector<Neighbor>& approx) {
    std::set<std::uint64_t> ids;
    for (const auto& a : approx) ids.insert(a.id);
    std::size_t h = 0;
    for (const auto& e : exact) h += ids.count(e.id);
    return h;
}

int main() {
    Dataset d = generate_clustered(2000, 16, 10, 10.0f, 0.5f, 5);
    VectorStore s(d.dim);
    s.add_bulk(d.ids, d.flat);
    Dataset q = generate_gaussian(20, 16, 99);

    IVFParams p;
    p.nlist = 10;
    IVFIndex ix(s, Metric::Euclidean, p);

    // lists partition the data
    std::vector<int> seen(s.size(), 0);
    bool nearest_ok = true;
    for (std::size_t c = 0; c < ix.nlist(); ++c)
        for (std::size_t i : ix.list(c)) {
            seen[i]++;
            if (nearest_centroid(s.get(i), ix.centroids().data(), ix.nlist(), s.dimension()) != c)
                nearest_ok = false;
        }
    bool once = true;
    for (int x : seen) if (x != 1) once = false;
    check(ix.nlist() == 10 && once, "every vector is in exactly one list");
    check(nearest_ok, "vectors are in their nearest centroid's list");

    // probing every list must equal brute force, for all metrics
    for (Metric m : {Metric::Euclidean, Metric::Cosine, Metric::DotProduct}) {
        IVFIndex full(s, m, p);
        bool same = true;
        for (std::size_t n = 0; n < 20; ++n) {
            const float* query = &q.flat[n * 16];
            auto e = brute_force_search(s, query, 10, m);
            auto a = full.search(query, 10, full.nlist());
            if (a.size() != e.size()) { same = false; continue; }
            for (std::size_t i = 0; i < e.size(); ++i)
                if (a[i].id != e[i].id) same = false;
        }
        check(same, "nprobe = nlist equals brute force");
    }

    // good recall on clustered data with a few probes
    for (Metric m : {Metric::Euclidean, Metric::Cosine}) {
        IVFIndex index(s, m, p);
        std::size_t found = 0;
        for (std::size_t n = 0; n < 50; ++n) {
            const float* query = s.get(n * 37);
            found += hits(brute_force_search(s, query, 10, m), index.search(query, 10, 3));
        }
        check(found >= 450, "recall@10 at least 0.9 with nprobe = 3");
    }

    // recall never decreases as nprobe grows
    bool monotone = true;
    for (std::size_t n = 0; n < 20; ++n) {
        const float* query = &q.flat[n * 16];
        auto e = brute_force_search(s, query, 10, Metric::Euclidean);
        std::size_t prev = 0;
        for (std::size_t probe = 1; probe <= 10; ++probe) {
            std::size_t h = hits(e, ix.search(query, 10, probe));
            if (h < prev) monotone = false;
            prev = h;
        }
        if (prev != 10) monotone = false;
    }
    check(monotone, "recall is non-decreasing in nprobe and reaches 1");

    // small training samples
    IVFParams small = p;
    small.train_size = 200;
    check(IVFIndex(s, Metric::Euclidean, small).search(s.get(0), 1, 10).at(0).id == 0, "sampled training");
    small.train_size = 1;
    check(IVFIndex(s, Metric::Euclidean, small).nlist() == 10, "train_size below nlist");

    // edge cases
    check(ix.search(s.get(0), 0, 3).empty(), "k = 0");
    check(ix.search(s.get(0), 5, 1000).size() == 5, "nprobe is clamped");
    check(throws([&] { ix.search(s.get(0), 5, 0); }), "nprobe = 0 throws");
    check(throws([&] { ix.search(std::vector<float>(3, 0.0f), 5, 1); }), "wrong dimension throws");

    IVFParams bad = p;
    bad.nlist = 0;
    check(throws([&] { IVFIndex x(s, Metric::Euclidean, bad); }), "nlist = 0 throws");
    bad.nlist = 2001;
    check(throws([&] { IVFIndex x(s, Metric::Euclidean, bad); }), "nlist > n throws");
    VectorStore empty(16);
    check(throws([&] { IVFIndex x(empty, Metric::Euclidean, p); }), "empty store throws");
    check(ix.candidates(s.get(0), 10) == s.size(), "all lists cover everything");
    check(ix.candidates(s.get(0), 1) <= ix.candidates(s.get(0), 3), "more probes, more candidates");
    check(ix.memory_bytes() >= s.size() * sizeof(std::size_t), "memory counts the lists");

    if (failures == 0) std::cout << "All IVF tests passed\n";
    return failures;
}