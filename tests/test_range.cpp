// Range query tests — owner: Hamza (T-06). AC-05 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-05.
TEST(range_lo_gt_hi_empty) {
    SKIP("enable when T-06 is done");
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "b", "2");
    root = pavl::insert(pool, root, "a", "1");
    DynamicArray<KeyValue> out;
    pavl::range(root, "z", "a", out);
    CHECK_EQ(out.size(), 0u);
}

// TODO(Hamza, T-06): write these yourself:
//   range_sorted                  (AC-05)
//   range_skips_tombstones        (AC-05)
//   range_at_old_version          (AC-05)
//   range_on_empty_tree
//   range_nodes_visited_near_log_n_plus_k   (T-06 done-when: count visited nodes)
