#include "vectorforge/datagen.hpp"
#include "vectorforge/kmeans.hpp"
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}
static bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

template <typename Fn>
static bool throws(Fn fn) {
    try { fn(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    using namespace vf;

    // ---- nearest_centroid ----
    {
        std::vector<float> cents = {0, 0, 10, 10, 5, 5};
        float p1[] = {1, 1}, p2[] = {9, 9}, p3[] = {5, 6};
        float d2 = -1.0f;
        check(nearest_centroid(p1, cents.data(), 3, 2, &d2) == 0 && near(d2, 2.0, 1e-5), "nearest: first");
        check(nearest_centroid(p2, cents.data(), 3, 2) == 1, "nearest: second");
        check(nearest_centroid(p3, cents.data(), 3, 2, &d2) == 2 && near(d2, 1.0, 1e-5), "nearest: third");
        std::vector<float> c2 = {0, 0, 10, 0};
        float tie[] = {5, 0};
        check(nearest_centroid(tie, c2.data(), 2, 2) == 0, "nearest: ties go to the lowest index");
    }

    // ---- the six-point paper example: optimum is {A,B,C} / {D,E,F}, inertia 8/3 ----
    const float pts[] = {1, 1, 1, 2, 2, 1, 8, 8, 9, 8, 8, 9};
    {
        bool all_ok = true;
        for (int mode = 0; mode < 2; ++mode) {
            for (std::uint32_t seed = 1; seed <= 10; ++seed) {
                KMeansOptions o;
                o.seed = seed;
                o.plus_plus = (mode == 1);
                KMeansResult r = kmeans(pts, 6, 2, 2, o);
                const auto& a = r.assignments;
                if (!r.converged || !near(r.inertia, 8.0 / 3.0, 1e-3)) all_ok = false;
                if (!(a[0] == a[1] && a[1] == a[2] && a[3] == a[4] && a[4] == a[5] && a[0] != a[3]))
                    all_ok = false;
            }
        }
        check(all_ok, "paper example: optimal split for every seed and init mode");

        KMeansOptions zero;
        zero.max_iterations = 0;
        KMeansResult r0 = kmeans(pts, 6, 2, 2, zero);
        check(r0.iterations == 0 && !r0.converged && r0.assignments.size() == 6, "max_iterations = 0");
    }

    // ---- clustered data: recover the true clusters and verify internal consistency ----
    {
        const std::size_t n = 300, dim = 8, K = 3;
        Dataset d = generate_clustered(n, dim, K, 10.0f, 0.5f, 7);
        KMeansOptions o;
        o.seed = 3;
        KMeansResult r = kmeans(d.flat.data(), n, dim, K, o);
        check(r.converged, "clustered: converges");

        // every true cluster maps to exactly one k-means cluster, and different true clusters differ
        std::uint32_t first_of[3] = {0, 0, 0};
        bool seen[3] = {false, false, false};
        bool pure = true;
        for (std::size_t i = 0; i < n; ++i) {
            std::uint32_t lab = d.labels[i];
            if (!seen[lab]) { seen[lab] = true; first_of[lab] = r.assignments[i]; }
            else if (first_of[lab] != r.assignments[i]) pure = false;
        }
        std::set<std::uint32_t> mapped;
        std::size_t used = 0;
        for (std::size_t l = 0; l < 3; ++l) if (seen[l]) { ++used; mapped.insert(first_of[l]); }
        check(pure, "clustered: each true cluster lands in one k-means cluster");
        check(mapped.size() == used, "clustered: different true clusters stay separate");

        // each point is assigned to its nearest centroid, and inertia matches
        bool nearest_ok = true;
        double inertia2 = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            float d2 = 0.0f;
            std::size_t c = nearest_centroid(&d.flat[i * dim], r.centroids.data(), K, dim, &d2);
            if (c != r.assignments[i]) nearest_ok = false;
            inertia2 += d2;
        }
        check(nearest_ok, "clustered: assignments are the nearest centroids");
        check(near(inertia2, r.inertia, 1e-3 * (1.0 + inertia2)), "clustered: inertia matches recomputation");

        // at convergence each centroid is the mean of its points
        std::vector<double> sums(K * dim, 0.0);
        std::vector<int> cnt(K, 0);
        for (std::size_t i = 0; i < n; ++i) {
            std::uint32_t a = r.assignments[i];
            cnt[a]++;
            for (std::size_t j = 0; j < dim; ++j) sums[a * dim + j] += d.flat[i * dim + j];
        }
        bool means_ok = true;
        for (std::size_t c = 0; c < K; ++c)
            if (cnt[c] > 0)
                for (std::size_t j = 0; j < dim; ++j)
                    if (!near(sums[c * dim + j] / cnt[c], r.centroids[c * dim + j], 1e-3)) means_ok = false;
        check(means_ok, "clustered: centroids are the means of their points");

        // same seed, same result
        KMeansResult r2 = kmeans(d.flat.data(), n, dim, K, o);
        check(r2.centroids == r.centroids && r2.assignments == r.assignments, "same seed gives same result");

        // k = 1: the centroid is the mean of all the data
        KMeansResult r1 = kmeans(d.flat.data(), n, dim, 1);
        bool one_ok = true;
        for (std::size_t j = 0; j < dim; ++j) {
            double s = 0.0;
            for (std::size_t i = 0; i < n; ++i) s += d.flat[i * dim + j];
            if (!near(s / n, r1.centroids[j], 1e-3)) one_ok = false;
        }
        for (auto a : r1.assignments) if (a != 0) one_ok = false;
        check(one_ok, "k = 1: centroid is the overall mean");
    }

    // ---- k = n: every point gets its own centroid ----
    {
        const float line[] = {0, 10, 20, 30, 40};
        KMeansResult r = kmeans(line, 5, 1, 5);
        std::set<std::uint32_t> distinct(r.assignments.begin(), r.assignments.end());
        check(near(r.inertia, 0.0, 1e-6) && distinct.size() == 5, "k = n: inertia 0, all separate");
    }

    // ---- identical points: no NaN, empty clusters keep their centroid ----
    {
        std::vector<float> same(10 * 2, 3.0f);
        for (int mode = 0; mode < 2; ++mode) {
            KMeansOptions o;
            o.plus_plus = (mode == 1);
            KMeansResult r = kmeans(same.data(), 10, 2, 3, o);
            bool ok = near(r.inertia, 0.0, 1e-9);
            for (float v : r.centroids) if (!std::isfinite(v) || v != 3.0f) ok = false;
            check(ok, "identical points: finite centroids, zero inertia");
        }
    }

    // ---- invalid arguments ----
    check(throws([&] { kmeans(pts, 6, 2, 0); }), "k = 0 throws");
    check(throws([&] { kmeans(pts, 6, 2, 7); }), "k > n throws");
    check(throws([&] { kmeans(pts, 6, 0, 2); }), "dim = 0 throws");
    check(throws([&] { kmeans(nullptr, 0, 2, 1); }), "n = 0 throws");

    if (failures == 0) std::cout << "All k-means tests passed\n";
    return failures;
}