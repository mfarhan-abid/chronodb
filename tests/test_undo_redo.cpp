// UNDO/REDO tests — task T-25. AC-22 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/UndoRedo.h"

TEST(undo_then_redo_unit) {
    UndoRedo ur;
    ur.recordChange(0);          // v0 -> v1
    ur.recordChange(1);          // v1 -> v2
    CHECK(ur.canUndo());
    CHECK_EQ(ur.undo(2), 1);     // restore v1's state; v2 goes on redo
    CHECK(ur.canRedo());
    CHECK_EQ(ur.redo(3), 2);     // restore v2's state
}

TEST(undo_twice_redo_once) {
    // AC-22: SET x3, UNDO x2 -> state of v1; REDO -> state of v2; each adds exactly one version.
    ChronoDB db;
    db.set("a", "1");            // v1
    db.set("a", "2");            // v2
    db.set("a", "3");            // v3
    std::string out;
    CHECK(db.undo().ok);         // v4 = v2
    CHECK(db.undo().ok);         // v5 = v1
    db.get("a", out);
    CHECK_EQ(out, std::string("1"));
    CHECK(db.redo().ok);         // v6 = v2
    db.get("a", out);
    CHECK_EQ(out, std::string("2"));
    CHECK_EQ(db.versions().head(), 6);
}

TEST(new_change_clears_redo) {
    ChronoDB db;
    db.set("a", "1");
    db.set("a", "2");
    db.undo();
    db.set("b", "x");
    CHECK_EQ(db.redo().message, std::string("nothing to redo"));
}

TEST(nothing_to_undo) {
    ChronoDB db;
    CHECK_EQ(db.undo().message, std::string("nothing to undo"));
    CHECK_EQ(db.redo().message, std::string("nothing to redo"));
    CHECK_EQ(db.versions().head(), 0);
}

TEST(undo_back_to_v0_and_zero_nodes) {
    ChronoDB db;
    db.set("a", "1");
    const std::size_t nodes = db.stats().nodesAllocated;
    CHECK(db.undo().ok);
    std::string out;
    CHECK(!db.get("a", out));
    CHECK_EQ(db.stats().nodesAllocated, nodes);
}

TEST(can_undo_can_redo_accessors) {
    // GUI-02 read-only accessors: they mirror the two stacks without changing anything.
    ChronoDB db;
    CHECK(!db.canUndo());
    CHECK(!db.canRedo());
    db.set("a", "1");
    CHECK(db.canUndo());
    CHECK(!db.canRedo());
    const int head = db.versions().head();
    CHECK(db.canUndo());                 // asking twice changes nothing
    CHECK_EQ(db.versions().head(), head);
    db.undo();
    CHECK(db.canRedo());
}
