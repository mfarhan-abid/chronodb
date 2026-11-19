// VERIFY / TAMPER tests — owner: Shivam (T-26). AC-25 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

// Example test (pattern only) — a clean store verifies.
TEST(clean_intact) {
    SKIP("enable when T-14 and T-26 are done");
    ChronoDB db;
    db.set("a", "1");
    db.set("b", "2");
    int firstBroken = 0;
    CHECK(db.verify("ALL", firstBroken).ok);
    CHECK_EQ(firstBroken, -1);
}

// TODO(Shivam, T-26): write these yourself:
//   tamper_detected_first_broken / earlier_seals_ok / merkle_changes_on_any_field / verify_single_version
