// HISTORY and BLAME tests — task T-13 (unit) and T-14 (through ChronoDB). AC-09, AC-10 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChangeLog.h"

TEST(history_order) {
    ChangeLog log;
    log.record("k", ChangeEvent{1, "66", false, "SET"});
    log.record("k", ChangeEvent{5, "76", false, "SET"});
    DynamicArray<ChangeEvent> out;
    log.history("k", out);
    CHECK_EQ(out.size(), 2u);
    CHECK_EQ(out[0].version, 1);
    CHECK_EQ(out[1].value, std::string("76"));
}

TEST(blame_last) {
    ChangeLog log;
    log.record("k", ChangeEvent{1, "66", false, "SET"});
    log.record("k", ChangeEvent{4, "", true, "DEL"});
    ChangeEvent ev{0, "", false, ""};
    CHECK(log.last("k", ev));
    CHECK_EQ(ev.version, 4);
    CHECK(ev.deleted);
    CHECK_EQ(ev.cause, std::string("DEL"));
}

TEST(unknown_key_has_no_history) {
    ChangeLog log;
    DynamicArray<ChangeEvent> out;
    log.history("nope", out);
    CHECK(out.empty());
    ChangeEvent ev{0, "", false, ""};
    CHECK(!log.last("nope", ev));
}

TEST(many_keys_survive_growth) {
    ChangeLog log;
    for (int i = 0; i < 5000; ++i) log.record("k" + std::to_string(i % 1000), ChangeEvent{i, std::to_string(i), false, "SET"});
    bool ok = true;
    for (int k = 0; k < 1000; ++k) {
        DynamicArray<ChangeEvent> out;
        log.history("k" + std::to_string(k), out);
        if (out.size() != 5u || out[0].version != k || out[4].version != k + 4000) ok = false;
    }
    CHECK(ok);
}

// TODO(T-14): through ChronoDB: includes_delete_rollback_undo / blame_gives_author_time_message
