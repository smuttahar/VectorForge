#include "vectorforge/brute_force.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}
static bool near(float x, float y) { return std::fabs(x - y) < 1e-4f; }

int main() {
    using namespace vf;

    // Hand-made 2D data
    VectorStore s(2);
    s.add(1, {0, 0});
    s.add(2, {1, 0});
    s.add(3, {0, 2});
    s.add(4, {5, 5});
    s.add(5, {-1, -1});

    // Euclidean, query (0,0). Squared distances: id1=0, id2=1, id5=2, id3=4, id4=50
    std::vector<float> q{0, 0};
    auto r = brute_force_search(s, q, 3, Metric::Euclidean);
    check(r.size() == 3 && r[0].id == 1 && r[1].id == 2 && r[2].id == 5, "euclid top3 order");
    check(r.size() == 3 && near(r[0].distance, 0) && near(r[1].distance, 1) && near(r[2].distance, 2),
          "euclid distances");

    // Pointer overload gives the same answer
    auto rp = brute_force_search(s, q.data(), 3, Metric::Euclidean);
    check(rp.size() == 3 && rp[0].id == 1 && rp[2].id == 5, "pointer overload");

    // K larger than the store returns everything, closest first
    auto all = brute_force_search(s, q, 10, Metric::Euclidean);
    check(all.size() == 5 && all[0].id == 1 && all[3].id == 3 && all[4].id == 4, "k > n");

    // k = 0 and empty store
    check(brute_force_search(s, q, 0, Metric::Euclidean).empty(), "k = 0");
    VectorStore empty(2);
    check(brute_force_search(empty, q, 3, Metric::Euclidean).empty(), "empty store");

    // A stored vector is its own nearest neighbour under Euclidean
    auto self = brute_force_search(s, s.find(4), 1, Metric::Euclidean);
    check(self.size() == 1 && self[0].id == 4 && near(self[0].distance, 0), "self query");

    // Cosine, query (1,0): id2 points the same way, id4 is 45 degrees away
    std::vector<float> qc{1, 0};
    auto rc = brute_force_search(s, qc, 2, Metric::Cosine);
    check(rc.size() == 2 && rc[0].id == 2 && rc[1].id == 4, "cosine top2");

    // Dot product, query (1,1): id4 has the biggest dot product (10), then id3 (2)
    std::vector<float> qd{1, 1};
    auto rd = brute_force_search(s, qd, 2, Metric::DotProduct);
    check(rd.size() == 2 && rd[0].id == 4 && rd[1].id == 3, "dot product top2");
    check(rd.size() == 2 && near(rd[0].distance, -10.0f), "dot distance is negated");

    // Wrong query dimension throws
    bool threw = false;
    std::vector<float> bad{1, 2, 3};
    try { brute_force_search(s, bad, 3, Metric::Euclidean); }
    catch (const std::invalid_argument&) { threw = true; }
    check(threw, "wrong query dimension throws");

    // Randomized cross-check against a full sort, for all three metrics
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> U(-1.0f, 1.0f);
        const std::size_t dim = 8, n = 200, k = 10;
        VectorStore rs(dim);
        for (std::size_t i = 0; i < n; ++i) {
            std::vector<float> v(dim);
            for (auto& x : v) x = U(rng);
            rs.add(i, v);
        }
        std::vector<float> rq(dim);
        for (auto& x : rq) x = U(rng);

        for (Metric m : {Metric::Euclidean, Metric::Cosine, Metric::DotProduct}) {
            std::vector<std::pair<float, std::uint64_t>> ref;
            for (std::size_t i = 0; i < n; ++i)
                ref.push_back({distance(m, rq.data(), rs.get(i), dim), rs.id_at(i)});
            std::sort(ref.begin(), ref.end());

            auto res = brute_force_search(rs, rq, k, m);
            bool ok = (res.size() == k);
            for (std::size_t i = 0; ok && i < k; ++i)
                ok = (res[i].id == ref[i].second);
            check(ok, "random cross-check vs full sort");
        }
    }

    if (failures == 0) std::cout << "All brute-force tests passed\n";
    return failures;
}