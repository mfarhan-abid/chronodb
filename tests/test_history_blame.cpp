// HISTORY and BLAME tests — owner: Shivam (T-12). AC-09, AC-10 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChangeLog.h"

// Example test (pattern only) — AC-09: events come back oldest first.
TEST(history_in_order) {
    SKIP("enable when T-12 is done");
    ChangeLog log;
    log.record("k", 1, "66", false);
    log.record("k", 5, "76", false);
    DynamicArray<ChangeEvent> out;
    log.history("k", out);
    CHECK_EQ(out.size(), 2u);
    CHECK_EQ(out[0].version, 1);
    CHECK_EQ(out[1].value, std::string("76"));
}

// TODO(Shivam, T-12): write these yourself:
//   history_includes_delete_and_rollback   (AC-09)
//   blame_last_change                      (AC-10: version, author, timestamp, message)
//   history_of_unknown_key_is_empty        (PRD §14: no history)
//   blame_of_unknown_key
