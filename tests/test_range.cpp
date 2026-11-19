// RANGE and KEYS tests — owner: Hamza (T-07). AC-05, AC-23 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-05.
TEST(lo_gt_hi_empty) {
    SKIP("enable when T-05 and T-07 are done");
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "b", "2", 1);
    root = pavl::insert(pool, root, "a", "1", 2);
    DynamicArray<KeyValue> out;
    pavl::range(root, "z", "a", out);
    CHECK_EQ(out.size(), 0u);
}

// TODO(Hamza, T-07): write these yourself:
//   range_sorted_inclusive / skips_tombstones / range_old_version / keys_prefix (AC-23) / keys_empty_prefix
//   keys_prefix_matches_nothing / nodes_visited_near_log_n_plus_k
