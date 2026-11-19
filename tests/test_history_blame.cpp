// HISTORY and BLAME tests — task T-13 (unit) and T-14 (through ChronoDB). AC-09, AC-10 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChangeLog.h"
#include "chronodb/ChronoDB.h"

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

TEST(includes_delete_rollback_undo) {
    ChronoDB db;
    db.set("m", "66");          // v1
    db.set("m", "96");          // v2
    db.del("m");                // v3
    db.rollback("v2");          // v4: m back to 96
    db.undo();                  // v5: state of v3, m deleted again
    DynamicArray<ChangeEvent> h;
    CHECK(db.history("m", h).ok);
    CHECK_EQ(h.size(), 5u);
    CHECK(h[0].version == 1 && h[0].value == "66");
    CHECK(h[2].deleted && h[2].cause == "DEL");
    CHECK(h[3].version == 4 && h[3].value == "96" && h[3].cause == "ROLLBACK");
    CHECK(h[4].deleted && h[4].cause == "UNDO");
    bool ordered = true;
    for (std::size_t i = 1; i < h.size(); ++i) if (h[i - 1].version >= h[i].version) ordered = false;
    CHECK(ordered);
}

TEST(blame_gives_author_time_message) {
    ChronoDB db;
    long long t = 0;
    Clock::parse("2026-11-20 23:47", t);
    db.clock().setFixed(t);
    db.setAuthor("clerk_ali");
    db.set("25k-0799:DS", "66");
    db.setAuthor("night_user");
    db.begin();
    db.set("25k-0799:DS", "96");
    db.commit("fix typo");
    ChangeEvent ev{0, "", false, ""};
    VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
    CHECK(db.blame("25k-0799:DS", ev, info).ok);
    CHECK_EQ(ev.version, 2);
    CHECK_EQ(ev.value, std::string("96"));
    CHECK_EQ(info.author, std::string("night_user"));
    CHECK_EQ(info.message, std::string("fix typo"));
    CHECK_EQ(Clock::format(info.time), std::string("2026-11-20 23:49"));   // 23:47 + 2 changes
    CHECK_EQ(db.blame("nobody", ev, info).message, std::string("no history"));
}
