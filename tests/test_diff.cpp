// Diff tests — owner: Farhan (T-10). AC-06 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/Diff.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — DIFF vN vN: no changes, one shared subtree skipped.
TEST(same_version_empty) {
    SKIP("enable when T-05 and T-10 are done");
    NodePool pool;
    const AVLNode* root = pavl::insert(pool, nullptr, "a", "1", 1);
    root = pavl::insert(pool, root, "b", "2", 2);
    DynamicArray<Change> out;
    DiffStats stats{0, 0, 0, 0, 0};
    diff(root, root, out, stats);
    CHECK_EQ(out.size(), 0u);
    CHECK_EQ(stats.skippedByPointer, 1u);
}

// TODO(Farhan, T-10): write these yourself:
//   add_remove_change / different_shapes_after_rotations / after_rollback / stats_small_case (hand-checked)
//   tombstone_counts_as_removed / far_rollback_stats_show_O_n
