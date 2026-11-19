// Diff tests — task T-10. AC-06 (05_Testing §2).
#include <random>
#include <string>

#include "TestFramework.h"
#include "chronodb/Diff.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {

void dump(const AVLNode* n, DynamicArray<KeyValue>& out) {
    if (n == nullptr) return;
    dump(n->left, out);
    if (!n->deleted) out.push_back(KeyValue{n->key, n->value});
    dump(n->right, out);
}

// Brute-force reference: dump both trees and merge the two sorted lists. Always O(n), always right.
void bruteDiff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out) {
    DynamicArray<KeyValue> da, db;
    dump(a, da);
    dump(b, db);
    std::size_t i = 0, j = 0;
    while (i < da.size() || j < db.size()) {
        if (j == db.size() || (i < da.size() && da[i].key < db[j].key)) {
            out.push_back(Change{Change::REMOVED, da[i].key, da[i].value, ""});
            ++i;
        } else if (i == da.size() || db[j].key < da[i].key) {
            out.push_back(Change{Change::ADDED, db[j].key, "", db[j].value});
            ++j;
        } else {
            if (da[i].value != db[j].value) out.push_back(Change{Change::CHANGED, da[i].key, da[i].value, db[j].value});
            ++i;
            ++j;
        }
    }
}

bool sameChanges(const DynamicArray<Change>& x, const DynamicArray<Change>& y) {
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (x[i].kind != y[i].kind || x[i].key != y[i].key || x[i].oldValue != y[i].oldValue ||
            x[i].newValue != y[i].newValue) return false;
    }
    return true;
}

bool diffMatchesBrute(const AVLNode* a, const AVLNode* b) {
    DynamicArray<Change> fast, slow;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(a, b, fast, stats);
    bruteDiff(a, b, slow);
    return sameChanges(fast, slow);
}

}  // namespace

TEST(same_version_empty) {
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "a", "1", 1);
    root = pavl::insert(pool, root, "b", "2", 2);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(root, root, out, stats);
    CHECK_EQ(out.size(), 0u);
    CHECK_EQ(stats.skippedByPointer, 1u);
    CHECK_EQ(stats.visited, 0u);
}

TEST(empty_vs_empty) {
    DynamicArray<Change> out;
    DiffStats stats{9, 9, 9, 9, 9};
    diff(nullptr, nullptr, out, stats);
    CHECK_EQ(out.size(), 0u);
    CHECK_EQ(stats.totalA + stats.totalB + stats.visited, 0u);
}

TEST(add_remove_change) {
    NodePool pool;
    const AVLNode* a = nullptr;
    a = pavl::insert(pool, a, "keep", "1", 1);
    a = pavl::insert(pool, a, "change", "old", 2);
    a = pavl::insert(pool, a, "remove", "x", 3);
    bool found = false;
    const AVLNode* b = pavl::insert(pool, a, "change", "new", 4);
    b = pavl::markDeleted(pool, b, "remove", 5, found);
    b = pavl::insert(pool, b, "add", "y", 6);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(a, b, out, stats);
    CHECK_EQ(out.size(), 3u);
    CHECK(out[0].kind == Change::ADDED && out[0].key == "add" && out[0].newValue == "y");
    CHECK(out[1].kind == Change::CHANGED && out[1].oldValue == "old" && out[1].newValue == "new");
    CHECK(out[2].kind == Change::REMOVED && out[2].key == "remove" && out[2].oldValue == "x");
}

TEST(stats_small_case) {
    // v1 = {a, b, c} with b at the root; v2 changes c. Hand-traced: open b and b' (2 visits), skip the shared
    // leaf a (1 skip), b == b' by key and value (no change), open c and c' (2 visits) -> CHANGED c.
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "b", "2", 1);
    v1 = pavl::insert(pool, v1, "a", "1", 2);
    v1 = pavl::insert(pool, v1, "c", "3", 3);
    const AVLNode* v2 = pavl::insert(pool, v1, "c", "30", 4);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(v1, v2, out, stats);
    CHECK_EQ(out.size(), 1u);
    CHECK(out[0].kind == Change::CHANGED && out[0].key == "c");
    CHECK_EQ(stats.visited, 4u);
    CHECK_EQ(stats.skippedByPointer, 1u);
    CHECK_EQ(stats.totalA, 3u);
    CHECK_EQ(stats.totalB, 3u);
}

TEST(different_shapes_after_rotations) {
    // Same final contents built in two different orders => different shapes, no shared nodes.
    NodePool pool;
    const AVLNode* asc = nullptr;
    const AVLNode* desc = nullptr;
    for (int i = 0; i < 200; ++i) asc = pavl::insert(pool, asc, "k" + std::to_string(1000 + i), "v", i + 1);
    for (int i = 199; i >= 0; --i) desc = pavl::insert(pool, desc, "k" + std::to_string(1000 + i), "v", 400 - i);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(asc, desc, out, stats);
    CHECK_EQ(out.size(), 0u);
    const AVLNode* changed = pavl::insert(pool, desc, "k1100", "different", 999);
    CHECK(diffMatchesBrute(asc, changed));
}

TEST(random_versions_match_brute_force) {
    // Many random pairs of versions (near and far apart), with SETs and DELs, compared against the brute force.
    std::mt19937 rng(99);
    NodePool pool;
    DynamicArray<const AVLNode*> roots;
    roots.push_back(nullptr);
    for (int v = 1; v <= 600; ++v) {
        const std::string key = "k" + std::to_string(rng() % 150);
        const AVLNode* r = roots.back();
        if (rng() % 4 == 0) {
            bool found = false;
            r = pavl::markDeleted(pool, r, key, v, found);
        } else {
            r = pavl::insert(pool, r, key, std::to_string(v), v);
        }
        roots.push_back(r);
    }
    bool allMatch = true;
    for (int t = 0; t < 300; ++t) {
        const std::size_t x = rng() % roots.size(), y = rng() % roots.size();
        if (!diffMatchesBrute(roots[x], roots[y])) allMatch = false;
    }
    CHECK(allMatch);
}

TEST(close_versions_visit_few_nodes) {
    // Supports the complexity claim: one SET apart in a 10,000-key tree => only about one path is visited.
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 0; i < 10000; ++i) r = pavl::insert(pool, r, "k" + std::to_string(100000 + i), "v", i + 1);
    const AVLNode* next = pavl::insert(pool, r, "k105000", "changed", 10001);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(r, next, out, stats);
    CHECK_EQ(out.size(), 1u);
    CHECK(stats.visited < 100);                        // vs 20,000 nodes in total
    CHECK(stats.skippedByPointer > 0);
}

TEST(tombstone_counts_as_removed) {
    NodePool pool;
    const AVLNode* a = pavl::insert(pool, nullptr, "x", "1", 1);
    bool found = false;
    const AVLNode* b = pavl::markDeleted(pool, a, "x", 2, found);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(a, b, out, stats);
    CHECK_EQ(out.size(), 1u);
    CHECK(out[0].kind == Change::REMOVED);
    out.clear();
    diff(b, a, out, stats);
    CHECK(out[0].kind == Change::ADDED);
}
