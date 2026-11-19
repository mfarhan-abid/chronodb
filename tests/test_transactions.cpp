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

// ---------- through ChronoDB (T-14) ----------

TEST(commit_one_version) {
    ChronoDB db;
    db.set("x", "0");
    const int before = db.versions().head();
    CHECK(db.begin().ok);
    db.set("a", "1");
    db.set("b", "2");
    db.set("c", "3");
    CHECK_EQ(db.versions().head(), before);          // staging creates no versions
    CHECK(db.commit("three marks").ok);
    CHECK_EQ(db.versions().head(), before + 1);      // exactly one version
    std::string out;
    CHECK(db.get("b", out));
    CHECK_EQ(out, std::string("2"));
    CHECK_EQ(db.versions().info(before + 1).message, std::string("three marks"));
}

TEST(abort_untouched) {
    ChronoDB db;
    db.set("a", "1");
    const int head = db.versions().head();
    const std::size_t nodes = db.stats().nodesAllocated;
    db.begin();
    db.set("a", "999");
    db.del("a");
    db.set("new", "x");
    CHECK(db.abort().ok);
    CHECK_EQ(db.versions().head(), head);
    CHECK_EQ(db.stats().nodesAllocated, nodes);      // staging never builds nodes
    std::string out;
    CHECK(db.get("a", out));
    CHECK_EQ(out, std::string("1"));
    CHECK(!db.get("new", out));
    CHECK(db.undo().ok);                             // the undo stack still holds only the SET
}

TEST(commit_or_abort_without_begin) {
    ChronoDB db;
    CHECK_EQ(db.commit("").message, std::string("no open transaction"));
    CHECK_EQ(db.abort().message, std::string("no open transaction"));
}

TEST(nested_begin_through_facade) {
    ChronoDB db;
    CHECK(db.begin().ok);
    const Status st = db.begin();
    CHECK(!st.ok);
    CHECK_EQ(st.message, std::string("nested transactions are not supported"));
}

TEST(commit_nothing_staged) {
    ChronoDB db;
    db.begin();
    const Status st = db.commit("");
    CHECK(st.ok);
    CHECK_EQ(st.message, std::string("nothing to commit"));
    CHECK_EQ(db.versions().head(), 0);
}

TEST(order_set_a1_a2) {
    ChronoDB db;
    db.begin();
    db.set("a", "1");
    db.set("a", "2");
    db.commit("");
    std::string out;
    CHECK(db.get("a", out));
    CHECK_EQ(out, std::string("2"));
}

TEST(refused_inside_txn) {
    ChronoDB db;
    db.set("a", "1");
    db.begin();
    CHECK_EQ(db.rollback("v0").message, std::string("finish the transaction first"));
    CHECK_EQ(db.undo().message, std::string("finish the transaction first"));
    CHECK_EQ(db.redo().message, std::string("finish the transaction first"));
    CHECK_EQ(db.tag("v1", "x", false).message, std::string("finish the transaction first"));
}

TEST(del_missing_cancels_whole_commit) {
    ChronoDB db;
    db.set("a", "1");
    db.begin();
    db.set("a", "2");
    db.del("ghost");
    CHECK(!db.commit("").ok);
    std::string out;
    db.get("a", out);
    CHECK_EQ(out, std::string("1"));                 // all or nothing
    CHECK_EQ(db.versions().head(), 1);
    CHECK(db.begin().ok);                            // the failed commit closed the transaction
}

TEST(set_then_del_same_key_in_one_commit) {
    ChronoDB db;
    db.set("a", "1");
    db.begin();
    db.set("a", "5");
    db.del("a");
    CHECK(db.commit("").ok);
    std::string out;
    CHECK(!db.get("a", out));
    CHECK(!db.versions().exists(3));
}
