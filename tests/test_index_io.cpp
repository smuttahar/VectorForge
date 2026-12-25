#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include "vectorforge/datagen.hpp"
#include "vectorforge/index_io.hpp"
using namespace vf;

static int failures = 0;
static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}
static void write_bytes(const std::string& path, const std::string& bytes) {
    std::ofstream(path, std::ios::binary) << bytes;
}
static bool load_fails(const std::string& path) {
    try { load_index(path); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    const std::string path = "test_tmp_index.idx";
    Dataset d = generate_clustered(500, 8, 5, 5.0f, 1.0f, 2);
    for (auto& id : d.ids) id = id * 7 + 100;
    VectorStore s(8);
    s.add_bulk(d.ids, d.flat);
    IVFParams p;
    p.nlist = 8;

    for (Metric m : {Metric::Cosine, Metric::Euclidean, Metric::DotProduct}) {
        IVFIndex built(s, m, p);
        save_index(path, built);
        LoadedIndex l = load_index(path);
        bool same = l.store->size() == 500 && l.index->metric() == m && l.index->nlist() == 8;
        for (std::size_t i = 0; same && i < 20; ++i) {
            auto a = built.search(s.get(i), 10, 3);
            auto b = l.index->search(s.get(i), 10, 3);
            same = a.size() == b.size();
            for (std::size_t j = 0; same && j < a.size(); ++j)
                same = a[j].id == b[j].id && a[j].distance == b[j].distance;
        }
        check(same, "round trip gives identical results");
    }

    std::ifstream in(path, std::ios::binary);
    const std::string good((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    check(load_fails("no_such_file.idx"), "missing file");
    std::string bad = good; bad[0] = 'X';
    write_bytes(path, bad); check(load_fails(path), "bad magic");
    write_bytes(path, good.substr(0, good.size() / 2)); check(load_fails(path), "truncated");
    write_bytes(path, good + "x"); check(load_fails(path), "extra bytes");
    bad = good; bad.replace(bad.size() - 8, 8, 8, '\xff');
    write_bytes(path, bad); check(load_fails(path), "corrupt list entry");
    bad = good; bad.replace(20, 8, 8, '\xff');
    write_bytes(path, bad); check(load_fails(path), "absurd vector count");

    IVFIndex stale(s, Metric::Euclidean, p);
    s.add(1, std::vector<float>(8, 0.0f));
    bool threw = false;
    try { save_index(path, stale); } catch (const std::exception&) { threw = true; }
    check(threw, "saving a stale index throws");

    std::remove(path.c_str());
    if (failures == 0) std::cout << "All index io tests passed\n";
    return failures;
}