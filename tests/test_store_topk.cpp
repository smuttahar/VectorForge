#include "vectorforge/topk.hpp"
#include "vectorforge/vector_store.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}

int main() {
    using namespace vf;

    // ---- VectorStore ----
    VectorStore s(3);
    check(s.dimension() == 3, "dimension");
    check(s.size() == 0, "starts empty");
    check(s.add(10, {1, 2, 3}), "add first");
    check(s.add(20, {4, 5, 6}), "add second");
    check(s.size() == 2, "size after adds");
    check(!s.add(10, {7, 8, 9}), "duplicate id rejected");
    check(s.size() == 2, "size unchanged after duplicate");
    check(s.contains(10) && !s.contains(99), "contains");

    bool threw = false;
    try { s.add(30, {1, 2}); } catch (const std::invalid_argument&) { threw = true; }
    check(threw, "wrong dimension throws");
    check(s.size() == 2, "size unchanged after bad dimension");

    check(s.id_at(1) == 20, "id_at");
    check(s.get(1)[0] == 4.0f && s.get(1)[2] == 6.0f, "get by index");
    const float* p = s.find(20);
    check(p != nullptr && p[1] == 5.0f, "find existing");
    check(s.find(99) == nullptr, "find missing");

    // ---- TopK ----
    TopK t(3);
    t.push(1, 5.0f);
    t.push(2, 1.0f);
    t.push(3, 3.0f);
    t.push(4, 0.5f);
    t.push(5, 4.0f);
    auto r = t.sorted();
    check(r.size() == 3, "topk size");
    check(r.size() == 3 && r[0].id == 4 && r[1].id == 2 && r[2].id == 3, "topk order");
    check(t.size() == 3, "sorted() does not consume the heap");

    TopK big(10);
    big.push(1, 2.0f);
    big.push(2, 1.0f);
    auto rb = big.sorted();
    check(rb.size() == 2 && rb[0].id == 2, "k larger than pushes");

    TopK zero(0);
    zero.push(1, 1.0f);
    check(zero.sorted().empty(), "k = 0");

    if (failures == 0) std::cout << "All store and topk tests passed\n";
    return failures;
}