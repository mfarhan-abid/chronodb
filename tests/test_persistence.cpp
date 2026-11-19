// Persistence tests — task T-05. AC-02, AC-03 (05_Testing §2, §4).
#include <random>
#include <string>

#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {

// Test-only in-order dump of the live pairs (RANGE is T-07; this test must not depend on it).
void dump(const AVLNode* n, DynamicArray<KeyValue>& out) {
    if (n == nullptr) return;
    dump(n->left, out);
    if (!n->deleted) out.push_back(KeyValue{n->key, n->value});
    dump(n->right, out);
}

bool sameContents(const DynamicArray<KeyValue>& a, const DynamicArray<KeyValue>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].key != b[i].key || a[i].value != b[i].value) return false;
    }
    return true;
}

}  // namespace

TEST(old_version_reads_old_value) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* v2 = pavl::insert(pool, v1, "a", "2", 2);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));      // v1 must be untouched by the update that made v2
    CHECK(pavl::get(v2, "a", out));
    CHECK_EQ(out, std::string("2"));
}

TEST(v0_empty) {
    // v0 is the empty database: its root is nullptr, so every GET @v0 is (nil).
    std::string out;
    CHECK(!pavl::get(nullptr, "a", out));
}

TEST(old_versions_unchanged_after_100k_updates) {
    // AC-03 (SET-only version for M1; DEL/ROLLBACK/UNDO and VERIFY ALL are added when T-06/T-12/T-25/T-26 land).
    // Snapshot 20 early versions, apply 100,000 more SETs, then re-read the snapshots entry by entry.
    // Any difference would mean a shared node was mutated.
    std::mt19937 rng(20261120);
    NodePool pool;
    DynamicArray<const AVLNode*> roots;
    roots.push_back(nullptr);                                    // v0
    const int keySpace = 1000;
    const int early = 2000, later = 100000;

    for (int v = 1; v <= early; ++v) {
        const std::string key = "k" + std::to_string(rng() % keySpace);
        roots.push_back(pavl::insert(pool, roots.back(), key, "v" + std::to_string(v), v));
    }
    const int sampleCount = 20;
    DynamicArray<KeyValue> snapshots[sampleCount];
    std::uint64_t hashes[sampleCount];
    for (int s = 0; s < sampleCount; ++s) {
        const std::size_t v = static_cast<std::size_t>(1 + s * (early / sampleCount));
        dump(roots[v], snapshots[s]);
        hashes[s] = roots[v]->hash;
    }

    for (int v = early + 1; v <= early + later; ++v) {
        const std::string key = "k" + std::to_string(rng() % keySpace);
        roots.push_back(pavl::insert(pool, roots.back(), key, "v" + std::to_string(v), v));
    }

    bool allSame = true;
    for (int s = 0; s < sampleCount; ++s) {
        const std::size_t v = static_cast<std::size_t>(1 + s * (early / sampleCount));
        DynamicArray<KeyValue> now;
        dump(roots[v], now);
        if (!sameContents(snapshots[s], now) || roots[v]->hash != hashes[s]) allSame = false;
    }
    CHECK(allSame);
    CHECK_EQ(roots.size(), static_cast<std::size_t>(early + later + 1));
}
