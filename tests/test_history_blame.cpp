// HISTORY and BLAME tests — owner: Shivam (T-13). AC-09, AC-10 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChangeLog.h"

// Example test (pattern only) — AC-09: events come back oldest first.
TEST(history_order) {
    SKIP("enable when T-13 is done");
    ChangeLog log;
    log.record("k", ChangeEvent{1, "66", false, "SET"});
    log.record("k", ChangeEvent{5, "76", false, "SET"});
    DynamicArray<ChangeEvent> out;
    log.history("k", out);
    CHECK_EQ(out.size(), 2u);
    CHECK_EQ(out[0].version, 1);
    CHECK_EQ(out[1].value, std::string("76"));
}

// TODO(Shivam, T-13): write these yourself:
//   includes_delete_rollback_undo / blame_last / history_unknown_key_empty / blame_unknown_key
