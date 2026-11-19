// Diff tests — owner: Farhan (T-10). AC-06 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/Diff.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-06: DIFF vN vN -> no differences.
TEST(diff_same_version_empty) {
    SKIP("enable when T-04 and T-10 are done");
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "a", "1");
    root = pavl::insert(pool, root, "b", "2");
    DynamicArray<Change> out;
    diff(root, root, out);
    CHECK_EQ(out.size(), 0u);
}

// TODO(Farhan, T-10): write these yourself:
//   diff_add_remove_change        (AC-06: exactly the added/removed/changed keys)
//   diff_after_rotations          (AC-06: different tree shapes, still correct)
//   diff_after_rollback           (AC-06)
//   diff_empty_vs_empty           (v0 v0)
//   diff_tombstone_counts_as_removed
//   diff_nodes_visited_small_when_few_changes   (supports the complexity claim; not "always proportional")
