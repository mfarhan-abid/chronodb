// Transaction tests — owner: Farhan (T-11). AC-08 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/TransactionManager.h"

// Example test (pattern only) — D-06: no nested transactions.
TEST(nested_rejected) {
    SKIP("enable when T-11 is done");
    TransactionManager tm;
    CHECK(tm.begin());
    CHECK(tm.isOpen());
    CHECK(!tm.begin());
}

// TODO(Farhan, T-11): write these yourself (most through ChronoDB):
//   commit_one_version / abort_untouched (head number, tree, hash, undo stack, node counter)
//   commit_without_begin / commit_nothing_staged / order_set_a1_a2 / refused_inside_txn (ROLLBACK, UNDO, REDO, TAG)
