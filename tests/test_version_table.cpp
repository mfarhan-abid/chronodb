// VersionTable and rollback tests — owner: Shivam (T-07, T-11). AC-07 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/VersionTable.h"

// Example test (pattern only) — v0 is the empty database.
TEST(v0_exists_and_is_empty) {
    SKIP("enable when T-07 is done");
    VersionTable vt;
    CHECK(vt.exists(0));
    CHECK_EQ(vt.head(), 0);
    CHECK(vt.rootOf(0) == nullptr);
    CHECK(!vt.exists(1));
    CHECK(!vt.exists(-1));
}

// TODO(Shivam, T-07/T-11): write these yourself:
//   rollback_creates_new_version  (AC-07)
//   rollback_to_v0                (AC-07)
//   later_versions_still_readable (AC-07)
//   info_returns_author_message_timestamp   (T-07)
//   hash_agrees_with_tree_after_rollback    (AC-07, invariant H-1)
