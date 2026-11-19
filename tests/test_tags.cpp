// Tag tests — T-24 (facade part done with T-14). AC-21 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

TEST(duplicate_rejected) {
    ChronoDB db;
    db.set("a", "1");
    CHECK(db.tag("v1", "first", false).ok);
    CHECK_EQ(db.tag("v1", "first", false).message, std::string("tag exists (use --force)"));
    CHECK(db.tag("v1", "first", true).ok);
}

TEST(resolve_in_get_diff_rollback) {
    ChronoDB db;
    db.set("a", "1");
    db.tag("@head", "marks-entered", false);
    db.set("a", "2");
    std::string out;
    bool found = false;
    CHECK(db.getAt("a", "@marks-entered", out, found).ok);
    CHECK_EQ(out, std::string("1"));
    DynamicArray<Change> ch;
    DiffStats st{0, 0, 0, 0, 0};
    CHECK(db.diff("@marks-entered", "@head", ch, st).ok);
    CHECK_EQ(ch.size(), 1u);
    CHECK(db.rollback("@marks-entered").ok);
    db.get("a", out);
    CHECK_EQ(out, std::string("1"));
}

TEST(force_moves) {
    ChronoDB db;
    db.set("a", "1");
    db.set("a", "2");
    db.tag("v1", "t", false);
    db.tag("v2", "t", true);
    int v = 0;
    CHECK(db.resolve("@t", v).ok);
    CHECK_EQ(v, 2);
}

TEST(bad_names_and_missing_tags) {
    ChronoDB db;
    CHECK(!db.tag("v0", "v3", false).ok);            // looks like a version
    CHECK(!db.tag("v0", "head", false).ok);
    int v = 0;
    CHECK_EQ(db.resolve("@nope", v).message, std::string("no tag 'nope'. Try TAGS."));
}

// TODO(T-24): tags shown in LOG and in the prompt (golden text through CommandParser)
