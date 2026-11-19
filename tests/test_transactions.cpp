// Transaction tests — owner: Farhan (T-09). AC-08 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/TransactionManager.h"

// Example test (pattern only) — D-06: no nested transactions.
TEST(nested_begin_rejected) {
    SKIP("enable when T-09 is done");
    TransactionManager tm;
    CHECK(tm.begin());
    CHECK(tm.isOpen());
    CHECK(!tm.begin());     // second BEGIN must be refused
}

// TODO(Farhan, T-09): write these yourself (most through the ChronoDB facade):
//   commit_makes_one_version      (AC-08: BEGIN + 3 SETs + COMMIT -> exactly one new version)
//   abort_leaves_everything       (AC-08: head number, tree and hash table unchanged)
//   commit_without_begin          (PRD §14: ERR no open transaction)
//   commit_with_no_changes        (PRD §14: nothing to commit, no new version)
//   order_matters_set_a1_set_a2   (05_Testing §3: a = 2 after COMMIT)
//   abort_after_set_and_del_same_key
