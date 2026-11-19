// Persistent AVL tests — owner: Hamza (T-05, T-06). AC-01, AC-04 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-01.
TEST(set_get) {
    SKIP("enable when T-05 is done");
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));
}

// TODO(Hamza, T-05/T-06): write these yourself:
//   update / all_four_rotations (1,2,3 -> RR; 3,2,1 -> LL; 3,1,2 -> LR; 1,3,2 -> RL)
//   height_within_avl_bound (sorted inserts 1..1000) / delete_hides / delete_keeps_history / delete_then_readd
//   very_long_key_10000_chars
