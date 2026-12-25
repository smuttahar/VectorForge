#include <iostream>
#include "vectorforge/datagen.hpp"
#include "vectorforge/eval.hpp"

static int failures = 0;
static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}

int main() {
    using namespace vf;
    std::vector<Neighbor> e = {{1, 0}, {2, 1}, {3, 2}, {4, 3}};
    check(recall_at_k(e, e) == 1.0, "identical");
    check(recall_at_k(e, {{4, 0}, {1, 1}, {9, 2}, {8, 3}}) == 0.5, "half, any order");
    check(recall_at_k(e, {}) == 0.0, "empty approx");
    check(recall_at_k({}, e) == 1.0, "empty exact");

    Dataset d = generate_clustered(1000, 8, 10, 5.0f, 1.0f, 3);
    VectorStore s(8);
    s.add_bulk(d.ids, d.flat);
    IVFParams p;
    p.nlist = 10;
    IVFIndex ix(s, Metric::Euclidean, p);
    std::vector<float> q = generate_gaussian(20, 8, 4).flat;

    EvalReport r = evaluate(s, ix, Metric::Euclidean, q, 5, {1, 10});
    check(r.rows.size() == 2 && r.brute_ms > 0.0, "one row per nprobe");
    check(r.rows.size() == 2 && r.rows[1].recall == 1.0, "full probe has recall 1");
    check(r.rows.size() == 2 && r.rows[0].recall <= r.rows[1].recall, "more probes, not worse");

    if (failures == 0) std::cout << "All eval tests passed\n";
    return failures;
}