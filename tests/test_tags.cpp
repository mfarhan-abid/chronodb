// Tag tests — owner: Shivam (T-24). AC-21 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

// Example test (pattern only) — a duplicate tag is rejected without --force.
TEST(duplicate_rejected) {
    SKIP("enable when T-14 and T-24 are done");
    ChronoDB db;
    db.set("a", "1");
    CHECK(db.tag("v1", "first", false).ok);
    CHECK(!db.tag("v1", "first", false).ok);
    CHECK(db.tag("v1", "first", true).ok);
}

// TODO(Shivam, T-24): write these yourself:
//   resolve_everywhere (GET / DIFF / ROLLBACK / TREE) / force_moves / no_such_tag_error
