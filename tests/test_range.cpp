// RANGE and KEYS tests — task T-07. AC-05, AC-23 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {
const AVLNode* marks(NodePool& pool) {
    const char* keys[] = {"25k-0801:DS", "25k-0580:DS", "25k-0799:DS", "25k-0612:DS", "25k-0455:DS",
                          "25k-0733:DS", "25k-0901:DS", "99k-0000:DS"};
    const AVLNode* r = nullptr;
    int v = 1;
    for (const char* k : keys) r = pavl::insert(pool, r, k, std::to_string(50 + v), v), ++v;
    return r;
}
}  // namespace

TEST(lo_gt_hi_empty) {
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "b", "2", 1);
    root = pavl::insert(pool, root, "a", "1", 2);
    DynamicArray<KeyValue> out;
    pavl::range(root, "z", "a", out);
    CHECK_EQ(out.size(), 0u);
}

TEST(range_sorted_inclusive) {
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 0; i < 26; ++i) r = pavl::insert(pool, r, std::string(1, static_cast<char>('a' + i)), "v", i + 1);
    DynamicArray<KeyValue> out;
    pavl::range(r, "c", "f", out);
    CHECK_EQ(out.size(), 4u);                       // c, d, e, f: both ends included
    CHECK_EQ(out[0].key, std::string("c"));
    CHECK_EQ(out[3].key, std::string("f"));
    out.clear();
    pavl::range(r, "cc", "ee", out);                // bounds that are not keys
    CHECK_EQ(out.size(), 2u);                       // d, e
}

TEST(skips_tombstones) {
    NodePool pool;
    const AVLNode* r = marks(pool);
    bool found = false;
    r = pavl::markDeleted(pool, r, "25k-0612:DS", 9, found);
    DynamicArray<KeyValue> out;
    pavl::range(r, "25k-0000", "25k-9999", out);
    CHECK_EQ(out.size(), 6u);
    bool sorted = true, noDeleted = true;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (i > 0 && !(out[i - 1].key < out[i].key)) sorted = false;
        if (out[i].key == "25k-0612:DS") noDeleted = false;
    }
    CHECK(sorted);
    CHECK(noDeleted);
}

TEST(range_old_version) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* v2 = pavl::insert(pool, v1, "b", "2", 2);
    DynamicArray<KeyValue> out;
    pavl::range(v1, "a", "z", out);
    CHECK_EQ(out.size(), 1u);
    out.clear();
    pavl::range(v2, "a", "z", out);
    CHECK_EQ(out.size(), 2u);
}

TEST(keys_prefix) {
    NodePool pool;
    const AVLNode* r = marks(pool);
    DynamicArray<KeyValue> out;
    pavl::prefix(r, "25k-07", out);                 // AC-23
    CHECK_EQ(out.size(), 2u);
    CHECK_EQ(out[0].key, std::string("25k-0733:DS"));
    CHECK_EQ(out[1].key, std::string("25k-0799:DS"));
}

TEST(keys_empty_prefix_lists_all) {
    NodePool pool;
    const AVLNode* r = marks(pool);
    DynamicArray<KeyValue> out;
    pavl::prefix(r, "", out);
    CHECK_EQ(out.size(), 8u);
    CHECK_EQ(pavl::liveCount(r), 8u);
}

TEST(keys_prefix_matches_nothing) {
    NodePool pool;
    const AVLNode* r = marks(pool);
    DynamicArray<KeyValue> out;
    pavl::prefix(r, "30k", out);
    CHECK_EQ(out.size(), 0u);
    pavl::prefix(nullptr, "a", out);
    CHECK_EQ(out.size(), 0u);
}

TEST(prefix_matches_brute_force) {
    // Every prefix of length 0..3 drawn from the keys must give exactly the keys that start with it.
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 0; i < 300; ++i) r = pavl::insert(pool, r, std::to_string(i * 7 % 1000), "v", i + 1);
    DynamicArray<KeyValue> all;
    pavl::range(r, "", "~", all);
    bool ok = true;
    for (std::size_t i = 0; i < all.size(); i += 13) {
        for (std::size_t len = 0; len <= 3 && len <= all[i].key.size(); ++len) {
            const std::string p = all[i].key.substr(0, len);
            DynamicArray<KeyValue> got;
            pavl::prefix(r, p, got);
            std::size_t expected = 0;
            for (std::size_t j = 0; j < all.size(); ++j) if (all[j].key.compare(0, p.size(), p) == 0) ++expected;
            if (got.size() != expected) ok = false;
        }
    }
    CHECK(ok);
}
