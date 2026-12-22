#include "vectorforge/datagen.hpp"
#include "vectorforge/metrics.hpp"
#include "vectorforge/text_io.hpp"
#include "vectorforge/vector_store.hpp"
#include <cmath>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}

template <typename Fn>
static bool throws(Fn fn) {
    try { fn(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    using namespace vf;

    // ---- Gaussian ----
    Dataset g = generate_gaussian(2000, 10, 123);
    check(g.dim == 10 && g.ids.size() == 2000 && g.flat.size() == 20000, "gaussian: shape");
    check(g.ids.front() == 0 && g.ids.back() == 1999, "gaussian: ids are 0..n-1");
    check(g.centers.empty() && g.labels.empty(), "gaussian: no centers or labels");

    double sum = 0, sumsq = 0;
    for (float x : g.flat) { sum += x; sumsq += static_cast<double>(x) * x; }
    double mean = sum / g.flat.size();
    double var = sumsq / g.flat.size() - mean * mean;
    check(std::fabs(mean) < 0.05, "gaussian: mean near 0");
    check(std::fabs(var - 1.0) < 0.05, "gaussian: variance near 1");

    check(g.flat == generate_gaussian(2000, 10, 123).flat, "gaussian: same seed, same data");
    check(g.flat != generate_gaussian(2000, 10, 124).flat, "gaussian: different seed, different data");

    VectorStore gs(g.dim);
    gs.add_bulk(g.ids, g.flat);
    check(gs.size() == 2000, "gaussian: loads into a store");

    check(generate_gaussian(0, 5, 1).ids.empty(), "gaussian: n = 0 is fine");
    check(throws([&] { generate_gaussian(10, 0, 1); }), "gaussian: dim 0 throws");

    // ---- Clustered ----
    const std::size_t n = 400, dim = 8, C = 4;
    Dataset c = generate_clustered(n, dim, C, 10.0f, 0.5f, 7);
    check(c.dim == dim && c.flat.size() == n * dim, "clustered: shape");
    check(c.centers.size() == C * dim && c.labels.size() == n && c.ids.size() == n, "clustered: sizes");

    std::vector<int> used(C, 0);
    bool labels_ok = true, nearest_ok = true;
    double own_sq = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (c.labels[i] >= C) { labels_ok = false; continue; }
        used[c.labels[i]]++;
        std::size_t best = 0;
        float best_d = 1e30f;
        for (std::size_t k = 0; k < C; ++k) {
            float d = euclidean_distance_squared(&c.flat[i * dim], &c.centers[k * dim], dim);
            if (d < best_d) { best_d = d; best = k; }
        }
        if (best != c.labels[i]) nearest_ok = false;
        own_sq += euclidean_distance_squared(&c.flat[i * dim], &c.centers[c.labels[i] * dim], dim);
    }
    check(labels_ok, "clustered: labels are in range");
    check(used[0] > 0 && used[1] > 0 && used[2] > 0 && used[3] > 0, "clustered: every cluster is used");
    check(nearest_ok, "clustered: each point is nearest to its own center");
    // expected squared distance to own center = dim * noise^2 = 8 * 0.25 = 2.0
    check(std::fabs(own_sq / n - 2.0) < 0.3, "clustered: noise level matches noise_stddev");

    check(c.flat == generate_clustered(n, dim, C, 10.0f, 0.5f, 7).flat, "clustered: same seed, same data");
    check(throws([&] { generate_clustered(10, 0, 2, 1.0f, 1.0f, 1); }), "clustered: dim 0 throws");
    check(throws([&] { generate_clustered(10, 2, 0, 1.0f, 1.0f, 1); }), "clustered: 0 clusters throws");
    check(throws([&] { generate_clustered(10, 2, 2, 0.0f, 1.0f, 1); }), "clustered: center stddev 0 throws");
    check(throws([&] { generate_clustered(10, 2, 2, 1.0f, -1.0f, 1); }), "clustered: negative noise throws");

    // ---- save_text / load_text round trip ----
    const std::string path = "test_tmp_gen.txt";
    Dataset r = generate_gaussian(50, 5, 9);
    save_text(path, r.ids, r.flat, r.dim);
    VectorStore l = load_text(path);
    bool same = (l.size() == 50 && l.dimension() == 5);
    for (std::size_t i = 0; same && i < 50; ++i) {
        same = (l.id_at(i) == r.ids[i]);
        for (std::size_t j = 0; same && j < 5; ++j)
            same = std::fabs(l.get(i)[j] - r.flat[i * 5 + j]) < 1e-6f;
    }
    check(same, "save_text then load_text round-trips");
    std::remove(path.c_str());

    check(throws([&] { save_text("x.txt", {1, 2}, {1, 2, 3}, 2); }), "save_text: size mismatch throws");
    check(throws([&] { save_text("no_such_dir/x.txt", {1}, {1.0f, 2.0f}, 2); }), "save_text: bad path throws");

    if (failures == 0) std::cout << "All datagen tests passed\n";
    return failures;
}