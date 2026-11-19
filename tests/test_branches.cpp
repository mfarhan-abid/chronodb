// Branch tests (stretch) — owner: Shivam (T-32). AC-27 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

// Example test (pattern only).
TEST(branch_reads_own_changes) {
    SKIP("stretch: enable when T-32 is done");
    ChronoDB db;
    db.set("a", "1");
    CHECK(db.branch("retake", "v1").ok);
    CHECK(db.checkout("retake").ok);
}

// TODO(Shivam, T-32): commits on both branches each read their own changes; LOG --graph shows the fork.
