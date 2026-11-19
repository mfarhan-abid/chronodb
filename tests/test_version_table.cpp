// VersionTable and ROLLBACK tests — owner: Shivam (T-08, T-12). AC-07 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/VersionTable.h"

// Example test (pattern only) — v0 is the empty database.
TEST(v0_exists_and_is_empty) {
    SKIP("enable when T-08 is done");
    VersionTable vt;
    CHECK(vt.exists(0));
    CHECK_EQ(vt.head(), 0);
    CHECK(vt.rootOf(0) == nullptr);
    CHECK(!vt.exists(1));
    CHECK(!vt.exists(-1));
}

// TODO(Shivam, T-08/T-12): write these yourself (rollback ones through ChronoDB):
//   rollback_new_version_zero_nodes / rollback_v0 / later_versions_readable / hash_agrees_after_rollback (H-1)
