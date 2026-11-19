// Persistent AVL tests — tasks T-04 (NodePool), T-05 (insert/get), T-06 (delete). AC-01, AC-04 (05_Testing §2).
#include <random>
#include <string>

#include "TestFramework.h"
#include "chronodb/Merkle.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {

// Checks the whole tree: BST order, stored heights, |balance| <= 1, Merkle hashes. Returns false on any problem.
bool validAVL(const AVLNode* n, const std::string* lo, const std::string* hi) {
    if (n == nullptr) return true;
    if (lo != nullptr && !(*lo < n->key)) return false;
    if (hi != nullptr && !(n->key < *hi)) return false;
    const int lh = pavl::height(n->left), rh = pavl::height(n->right);
    if (n->height != 1 + (lh > rh ? lh : rh)) return false;
    if (lh - rh > 1 || rh - lh > 1) return false;
    if (n->hash != merkle::nodeHash(n->key, n->value, n->deleted, n->left ? n->left->hash : 0,
                                    n->right ? n->right->hash : 0)) return false;
    return validAVL(n->left, lo, &n->key) && validAVL(n->right, &n->key, hi);
}

bool validAVL(const AVLNode* root) { return validAVL(root, nullptr, nullptr); }

// Records which kinds of trace events happened.
class KindRecorder : public TraceSink {
public:
    void on(const TraceEvent& e) override { kinds.push_back(e.kind); }
    bool saw(TraceEvent::Kind k) const {
        for (std::size_t i = 0; i < kinds.size(); ++i) if (kinds[i] == k) return true;
        return false;
    }
    DynamicArray<TraceEvent::Kind> kinds;
};

std::string padded(int i) {
    std::string s = std::to_string(i);
    return std::string(s.size() < 6 ? 6 - s.size() : 0, '0') + s;   // "000042": byte order = numeric order
}

}  // namespace

// ---------- T-04: NodePool + AVLNode ----------

TEST(pool_leaf_and_parent) {
    NodePool pool;
    CHECK_EQ(pool.allocated(), 0u);
    const AVLNode* leaf = pool.make("b", "2", false, nullptr, nullptr, 1);
    CHECK_EQ(leaf->height, 1);
    CHECK_EQ(leaf->bornIn, 1);
    CHECK_EQ(leaf->hash, merkle::nodeHash("b", "2", false, 0, 0));
    const AVLNode* parent = pool.make("c", "3", false, leaf, nullptr, 2);
    CHECK_EQ(parent->height, 2);
    CHECK(parent->left == leaf);
    CHECK_EQ(parent->hash, merkle::nodeHash("c", "3", false, leaf->hash, 0));
    CHECK_EQ(pool.allocated(), 2u);
}

TEST(pool_counts_many) {
    NodePool pool;
    const AVLNode* chain = nullptr;
    for (int i = 0; i < 10000; ++i) chain = pool.make("k", "v", false, nullptr, chain, i);
    CHECK_EQ(pool.allocated(), 10000u);
    CHECK_EQ(chain->height, 10000);     // a deliberately unbalanced chain: the pool does not care about shape
}

// ---------- T-05: insert + get (AC-01) ----------

TEST(set_get) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));
    CHECK(!pavl::get(v1, "b", out));
    CHECK(!pavl::get(nullptr, "a", out));
}

TEST(update) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* v2 = pavl::insert(pool, v1, "a", "2", 2);
    std::string out;
    CHECK(pavl::get(v2, "a", out));
    CHECK_EQ(out, std::string("2"));
    CHECK(v1 != v2);                    // a new root, not a modified one
    CHECK_EQ(v2->bornIn, 2);
}

TEST(all_four_rotations) {
    struct Case { const char* a; const char* b; const char* c; TraceEvent::Kind rotation; };
    const Case cases[] = {
        {"1", "2", "3", TraceEvent::ROTATE_RR},
        {"3", "2", "1", TraceEvent::ROTATE_LL},
        {"3", "1", "2", TraceEvent::ROTATE_LR},
        {"1", "3", "2", TraceEvent::ROTATE_RL},
    };
    for (const Case& c : cases) {
        NodePool pool;
        KindRecorder rec;
        const AVLNode* r = pavl::insert(pool, nullptr, c.a, "x", 1, &rec);
        r = pavl::insert(pool, r, c.b, "x", 2, &rec);
        r = pavl::insert(pool, r, c.c, "x", 3, &rec);
        CHECK(rec.saw(c.rotation));
        CHECK_EQ(r->key, std::string("2"));       // every case ends balanced with "2" on top
        CHECK_EQ(r->height, 2);
        CHECK(validAVL(r));
    }
}

TEST(height_within_avl_bound_sorted_inserts) {
    // Sorted inserts are the worst case for a plain BST (height n); AVL keeps height <= 1.44*log2(n+2).
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 1; i <= 1000; ++i) r = pavl::insert(pool, r, padded(i), "v", i);
    CHECK(validAVL(r));
    CHECK(r->height <= 14);             // 1.44 * log2(1002) = 14.35
    std::string out;
    CHECK(pavl::get(r, padded(1), out));
    CHECK(pavl::get(r, padded(1000), out));
}

TEST(random_inserts_keep_invariants) {
    std::mt19937 rng(7);
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 1; i <= 10000; ++i) {
        r = pavl::insert(pool, r, padded(static_cast<int>(rng() % 5000)), std::to_string(i), i);
        if (i % 2500 == 0) CHECK(validAVL(r));
    }
}

TEST(average_new_nodes_within_bound) {
    // G-2: new nodes per SET should be about the path length, <= 1.44*log2(n)+2 on average.
    std::mt19937 rng(11);
    NodePool pool;
    const AVLNode* r = nullptr;
    const int ops = 10000;
    for (int i = 1; i <= ops; ++i) r = pavl::insert(pool, r, padded(static_cast<int>(rng() % 100000)), "v", i);
    const double average = static_cast<double>(pool.allocated()) / ops;
    CHECK(average <= 21.2);             // 1.44 * log2(10002) + 2 = 21.13
}

TEST(very_long_key_10000_chars) {
    NodePool pool;
    const std::string longKey(10000, 'k');
    const AVLNode* r = pavl::insert(pool, nullptr, longKey, "v", 1);
    r = pavl::insert(pool, r, "short", "s", 2);
    std::string out;
    CHECK(pavl::get(r, longKey, out));
    CHECK_EQ(out, std::string("v"));
}

// ---------- T-06: tombstone delete (AC-04) ----------

TEST(delete_hides) {
    NodePool pool;
    const AVLNode* r = pavl::insert(pool, nullptr, "a", "1", 1);
    r = pavl::insert(pool, r, "b", "2", 2);
    bool found = false;
    const AVLNode* d = pavl::markDeleted(pool, r, "a", 3, found);
    CHECK(found);
    std::string out;
    CHECK(!pavl::get(d, "a", out));
    CHECK(pavl::get(d, "b", out));
    CHECK(validAVL(d));
    CHECK_EQ(d->height, r->height);          // tombstones never change the shape
}

TEST(delete_keeps_history) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    bool found = false;
    const AVLNode* v2 = pavl::markDeleted(pool, v1, "a", 2, found);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));
    CHECK(!pavl::get(v2, "a", out));
    CHECK(v1->hash != v2->hash);             // the deleted flag is part of the Merkle hash
}

TEST(delete_then_readd) {
    NodePool pool;
    const AVLNode* r = pavl::insert(pool, nullptr, "a", "1", 1);
    bool found = false;
    r = pavl::markDeleted(pool, r, "a", 2, found);
    r = pavl::insert(pool, r, "a", "5", 3);
    std::string out;
    CHECK(pavl::get(r, "a", out));
    CHECK_EQ(out, std::string("5"));
}

TEST(delete_absent_found_false) {
    NodePool pool;
    const AVLNode* r = pavl::insert(pool, nullptr, "a", "1", 1);
    const std::size_t before = pool.allocated();
    bool found = true;
    CHECK(pavl::markDeleted(pool, r, "zzz", 2, found) == r);   // same root: no new version
    CHECK(!found);
    const AVLNode* d = pavl::markDeleted(pool, r, "a", 2, found);
    CHECK(pavl::markDeleted(pool, d, "a", 3, found) == d);     // already deleted
    CHECK(!found);
    CHECK(pavl::markDeleted(pool, nullptr, "a", 1, found) == nullptr);
    CHECK(!found);
    CHECK_EQ(pool.allocated(), before + 1);                    // only the one real delete allocated
}

TEST(delete_traces_tombstone) {
    NodePool pool;
    KindRecorder rec;
    const AVLNode* r = pavl::insert(pool, nullptr, "a", "1", 1);
    bool found = false;
    pavl::markDeleted(pool, r, "a", 2, found, &rec);
    CHECK(rec.saw(TraceEvent::TOMBSTONE));
    CHECK(rec.saw(TraceEvent::DONE));
}
