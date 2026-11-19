// UNDO/REDO tests — owner: Farhan (T-25). AC-22 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/UndoRedo.h"

// Example test (pattern only) — the two-stack movement (D-15).
TEST(undo_then_redo_unit) {
    SKIP("enable when T-02 and T-25 are done");
    UndoRedo ur;
    ur.recordChange(0);          // v0 -> v1
    ur.recordChange(1);          // v1 -> v2
    CHECK(ur.canUndo());
    CHECK_EQ(ur.undo(2), 1);     // restore v1's state; v2 goes on redo
    CHECK(ur.canRedo());
    CHECK_EQ(ur.redo(3), 2);     // restore v2's state
}

// TODO(Farhan, T-25): write these yourself (through ChronoDB):
//   undo_twice_redo_once (AC-22) / new_change_clears_redo / one_version_each / nothing_to_undo / hash_ok_after_undo
