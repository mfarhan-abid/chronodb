// Time query tests — VersionTable::atOrBefore (T-08) and the CLOCK command (T-23). AC-20 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/VersionTable.h"

namespace {
// v1..v4 at times 1000, 1060, 1060, 1200 (two versions in the same minute on purpose).
void build(VersionTable& vt) {
    vt.commit(nullptr, "t", "v1", 1000, 0, 0);
    vt.commit(nullptr, "t", "v2", 1060, 0, 0);
    vt.commit(nullptr, "t", "v3", 1060, 0, 0);
    vt.commit(nullptr, "t", "v4", 1200, 0, 0);
}
}  // namespace

TEST(before_v1_error) {
    VersionTable vt;
    build(vt);
    CHECK_EQ(vt.atOrBefore(999), -1);
    CHECK_EQ(vt.atOrBefore(1000), 1);
}

TEST(exact_match) {
    VersionTable vt;
    build(vt);
    CHECK_EQ(vt.atOrBefore(1200), 4);
}

TEST(many_versions_same_time_gives_the_latest) {
    VersionTable vt;
    build(vt);
    CHECK_EQ(vt.atOrBefore(1060), 3);
}

TEST(between_versions) {
    VersionTable vt;
    build(vt);
    CHECK_EQ(vt.atOrBefore(1100), 3);
    CHECK_EQ(vt.atOrBefore(1059), 1);
}

TEST(after_head) {
    VersionTable vt;
    build(vt);
    CHECK_EQ(vt.atOrBefore(999999), 4);
}

TEST(empty_table_has_no_answer) {
    VersionTable vt;
    CHECK_EQ(vt.atOrBefore(5000), -1);
}

// TODO(T-23): clock_backwards_rejected / malformed_time_reference (through CommandParser)

// ---------- T-23 through the CLI ----------
#include <sstream>
#include <string>

#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

TEST(clock_backwards_rejected) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored, out;
    parser.execute("CLOCK \"2026-11-20 22:00\"", ignored);
    parser.execute("SET a 1", ignored);
    parser.execute("CLOCK \"2026-11-20 09:00\"", out);
    CHECK_EQ(out.str(), std::string("ERR clock cannot move backwards (head v1 is at 2026-11-20 22:01)\n"));
}

TEST(malformed_time_reference) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("GET a @\"2026-13-40 10:00\"", out);
    CHECK_EQ(out.str(), std::string("ERR malformed time '2026-13-40 10:00' (use \"YYYY-MM-DD HH:MM\")\n"));
}

TEST(times_never_decrease_after_clock_real) {
    ChronoDB db;
    long long future = 0;
    Clock::parse("2099-01-01 00:00", future);
    db.clock().setFixed(future);
    db.set("a", "1");
    db.clock().useReal();
    db.set("a", "2");
    CHECK(db.versions().info(2).time >= db.versions().info(1).time);
}
