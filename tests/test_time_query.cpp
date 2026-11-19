// Time query tests — owner: Shivam (T-23). AC-20 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/VersionTable.h"

// Example test (pattern only) — a time before v1 has no version.
TEST(before_v1_error) {
    SKIP("enable when T-08 is done");
    VersionTable vt;
    vt.commit(nullptr, "t", "first", 1000, 0, 0);
    CHECK_EQ(vt.atOrBefore(999), -1);
    CHECK_EQ(vt.atOrBefore(1000), 1);
}

// TODO(Shivam, T-23): write these yourself:
//   exact_match / between_versions / after_head / many_versions_same_second / clock_backwards_rejected
//   malformed_time ("2026-13-40")
