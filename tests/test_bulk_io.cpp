#include "vectorforge/text_io.hpp"
#include "vectorforge/vector_store.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}

static void write_file(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    f << content;
}

template <typename Fn>
static bool throws(Fn fn) {
    try { fn(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    using namespace vf;

    // ---- add_bulk ----
    VectorStore s(2);
    s.add(1, {1, 2});
    s.add_bulk({10, 11, 12}, {1, 1, 2, 2, 3, 3});
    check(s.size() == 4, "bulk adds three");
    check(s.contains(10) && s.contains(11) && s.contains(12), "bulk ids present");
    check(s.find(11) && s.find(11)[0] == 2.0f && s.find(11)[1] == 2.0f, "bulk vector 11");
    check(s.find(12) && s.find(12)[1] == 3.0f, "bulk vector 12");
    check(s.id_at(1) == 10 && s.id_at(3) == 12, "bulk keeps order");

    check(throws([&] { s.add_bulk({20, 21}, {1, 2, 3}); }), "wrong flat size throws");
    check(s.size() == 4, "size unchanged after wrong flat size");

    check(throws([&] { s.add_bulk({30, 10}, {1, 1, 2, 2}); }), "duplicate with store throws");
    check(s.size() == 4 && !s.contains(30), "all-or-nothing: store duplicate");

    check(throws([&] { s.add_bulk({40, 40}, {1, 1, 2, 2}); }), "duplicate inside batch throws");
    check(s.size() == 4 && !s.contains(40), "all-or-nothing: batch duplicate");

    s.add_bulk(std::vector<std::uint64_t>{}, std::vector<float>{});
    check(s.size() == 4, "empty batch is a no-op");

    // ---- load_text ----
    const std::string path = "test_tmp_vectors.txt";

    write_file(path, "# comment\n\n1 0.5 1.5 2.5\n2 -1 0 1e2\n   \n3 7 8 9\n");
    VectorStore l = load_text(path);
    check(l.dimension() == 3 && l.size() == 3, "load: dimension and size");
    const float* p2 = l.find(2);
    check(p2 && p2[0] == -1.0f && p2[2] == 100.0f, "load: values and exponent");
    check(l.find(1) && l.find(1)[1] == 1.5f, "load: float values");
    check(l.id_at(0) == 1 && l.id_at(2) == 3, "load: order preserved");

    write_file(path, "1 1 2\r\n2 3 4\r\n");
    check(load_text(path).size() == 2, "load: windows line endings");

    write_file(path, "1 1 2\n2 1 2 3\n");
    check(throws([&] { load_text(path); }), "load: inconsistent dimension throws");

    write_file(path, "1 1 abc\n");
    check(throws([&] { load_text(path); }), "load: non-numeric value throws");

    write_file(path, "x 1 2\n");
    check(throws([&] { load_text(path); }), "load: bad id throws");

    write_file(path, "5\n");
    check(throws([&] { load_text(path); }), "load: id with no values throws");

    write_file(path, "1 1 2\n1 3 4\n");
    check(throws([&] { load_text(path); }), "load: duplicate ids throw");

    write_file(path, "# nothing here\n\n");
    check(throws([&] { load_text(path); }), "load: no vectors throws");

    check(throws([&] { load_text("definitely_missing_file.txt"); }), "load: missing file throws");

    std::remove(path.c_str());

    if (failures == 0) std::cout << "All bulk and io tests passed\n";
    return failures;
}