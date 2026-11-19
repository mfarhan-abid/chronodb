// Persistent AVL tests — tasks T-04 (NodePool), T-05, T-06. AC-01, AC-04 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/Merkle.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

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
    // The destructor frees all 10,000 nodes; the leak check (06_Deployment §4) proves it.
}

// ---------- T-05: insert + get ----------

TEST(set_get) {
    SKIP("enable when T-05 is done");
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));
}
