// Transaction tests — task T-11 (unit) and T-14 (through ChronoDB). AC-08 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/TransactionManager.h"

TEST(nested_rejected) {
    TransactionManager tm;
    CHECK(tm.begin());
    CHECK(tm.isOpen());
    CHECK(!tm.begin());
}

TEST(take_all_returns_staging_order) {
    TransactionManager tm;
    tm.begin();
    tm.stage(StagedOp{StagedOp::SET, "a", "1"});
    tm.stage(StagedOp{StagedOp::SET, "a", "2"});
    tm.stage(StagedOp{StagedOp::DEL, "b", ""});
    CHECK_EQ(tm.staged(), 3u);
    DynamicArray<StagedOp> ops;
    tm.takeAll(ops);
    CHECK_EQ(ops.size(), 3u);
    CHECK_EQ(ops[0].value, std::string("1"));
    CHECK_EQ(ops[1].value, std::string("2"));
    CHECK(ops[2].kind == StagedOp::DEL);
    CHECK(!tm.isOpen());
    CHECK_EQ(tm.staged(), 0u);
}

TEST(abort_drops_everything) {
    TransactionManager tm;
    tm.begin();
    tm.stage(StagedOp{StagedOp::SET, "a", "1"});
    tm.abort();
    CHECK(!tm.isOpen());
    CHECK_EQ(tm.staged(), 0u);
    CHECK(tm.begin());               // can start again
}

// TODO(T-14): through ChronoDB: commit_one_version / abort_untouched / commit_without_begin / commit_nothing_staged
//             order_set_a1_a2 / refused_inside_txn
