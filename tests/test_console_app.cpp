// Menu console tests — CON-04 (driver: Shivam). Scripted answers through std::istringstream, plain mode, fixed clock.
// Each script starts with "y\n\n": load the sample class (v1..v8 at 09:01..09:08) and keep the default author.
#include <fstream>
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/ConsoleApp.h"

namespace {

std::string run(ChronoDB& db, const std::string& answers) {
    long long t = 0;
    Clock::parse("2026-11-20 09:00", t);
    if (db.versions().head() == 0) db.clock().setFixed(t);
    std::istringstream in(answers);
    std::ostringstream out;
    console::ConsoleApp app(db, in, out, true);
    app.run();
    return out.str();
}

bool has(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::string valueOf(const ChronoDB& db, const std::string& key) {
    std::string v;
    return db.get(key, v) ? v : "(nil)";
}

}  // namespace

TEST(console_startup_with_sample_data) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n0\n");
    CHECK(has(out, "Loaded 8 sample marks: versions v1 to v8"));
    CHECK(has(out, "head v8  -  8 keys  -  author: clerk_ali"));
    CHECK(has(out, "Goodbye."));
    CHECK_EQ(db.versions().head(), 8);
    CHECK_EQ(db.versions().info(1).author, std::string("clerk_ali"));
}

TEST(console_add_student_mark) {
    ChronoDB db;
    // 2 add -> 1 student mark -> new roll -> subject 1 (DS) -> mark 76 -> confirm -> no more
    const std::string out = run(db, "y\n\n2\n1\n25k-0123\n1\n76\ny\nn\n0\n");
    CHECK_EQ(valueOf(db, "25k-0123:DS"), std::string("76"));
    CHECK(has(out, "Add 25k-0123:DS = 76?"));
    CHECK(has(out, "Saved as v9. Only the path to this key was copied ("));
}

TEST(console_invalid_mark_rejected_then_accepted) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n2\n1\n25k-0123\n1\n150\nabc\n76\ny\nn\n0\n");
    CHECK(has(out, "150 is out of range. Please type a number from 0 to 100."));
    CHECK(has(out, "\"abc\" is not a whole number."));
    CHECK_EQ(valueOf(db, "25k-0123:DS"), std::string("76"));
}

TEST(console_change_existing_mark) {
    ChronoDB db;
    // keys sorted: 1 0455, 2 0580, 3 0612, 4 0733, 5 0799 ... ; change 0799 from 66 to 96
    const std::string out = run(db, "y\n\n2\n1\n5\n96\ny\nn\n0\n");
    CHECK(has(out, "Current value of 25k-0799:DS: 66"));
    CHECK(has(out, "Change 25k-0799:DS from 66 to 96?"));
    CHECK_EQ(valueOf(db, "25k-0799:DS"), std::string("96"));
}

TEST(console_delete_confirm_and_cancel) {
    ChronoDB db;
    std::string out = run(db, "y\n\n3\n5\nn\n0\n");
    CHECK(has(out, "Nothing deleted."));
    CHECK_EQ(db.versions().head(), 8);
    ChronoDB db2;
    out = run(db2, "y\n\n3\n5\ny\n0\n");
    CHECK(has(out, "Deleted in v9. Older versions still have it"));
    CHECK_EQ(valueOf(db2, "25k-0799:DS"), std::string("(nil)"));
}

TEST(console_search_with_did_you_mean) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n4\n25k-0798\ny\n1\n1\n0\n");
    CHECK(has(out, "No key starts with 25k-0798. Did you mean 25k-0799:DS?"));
    CHECK(has(out, "Timeline of 25k-0799:DS"));
}

TEST(console_time_travel_by_version) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n5\n1\nv3\nn\n0\n");
    CHECK(has(out, "Data at v3"));
    CHECK(has(out, "25k-0580:DS"));
    CHECK(!has(out, "25k-0612:DS  84"));          // added in v4, not visible at v3
    CHECK_EQ(db.versions().head(), 8);           // "n" = not restored
}

TEST(console_time_travel_by_clock_time) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n5\n2\n2026-11-20 09:03\nn\n0\n");
    CHECK(has(out, "At 2026-11-20 09:03 the current version was v3 (found by binary search in"));
}

TEST(console_compare_versions) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n6\nv2\nv5\n0\n");
    CHECK(has(out, "added    25k-0455:DS = 59"));
    CHECK(has(out, "added    25k-0612:DS = 84"));
    CHECK(has(out, "added    25k-0799:DS = 66"));
    CHECK(has(out, "Looked at "));
}

TEST(console_history_and_blame) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n7\n5\n0\n");
    CHECK(has(out, "Timeline of 25k-0799:DS"));
    CHECK(has(out, "Last changed by clerk_ali in v3 at 09:03"));
}

TEST(console_undo_redo_restore) {
    ChronoDB db;
    run(db, "y\n\n8\n1\ny\n0\n");                // undo v8 (99k-0000 added) -> v9
    CHECK_EQ(valueOf(db, "99k-0000:DS"), std::string("(nil)"));
    run(db, "\n8\n2\ny\n0\n");                    // redo -> v10
    CHECK_EQ(valueOf(db, "99k-0000:DS"), std::string("50"));
    const std::string out = run(db, "\n8\n3\nv2\ny\n0\n");
    CHECK(has(out, "state of v2"));
    CHECK_EQ(db.stats().liveKeys, 2u);
}

TEST(console_undo_disabled_reason) {
    ChronoDB db;
    const std::string out = run(db, "n\n\n8\n1\n0\n0\n");
    CHECK(has(out, "nothing to undo yet"));
    CHECK_EQ(db.versions().head(), 0);
}

TEST(console_group_save_as_one_version) {
    ChronoDB db;
    // 9 group -> 1 add (new mark 25k-0123 DS 70) -> 2 delete 0799 -> 4 save with message
    const std::string out = run(db, "y\n\n9\n1\n1\n25k-0123\n1\n70\ny\nn\n2\n5\ny\n4\ntwo fixes\n0\n");
    CHECK(has(out, "[transaction: 1 staged]"));
    CHECK(has(out, "v9 created (2 changes in one version)"));
    CHECK_EQ(db.versions().head(), 9);
    CHECK_EQ(db.versions().info(9).message, std::string("two fixes"));
    CHECK_EQ(valueOf(db, "25k-0123:DS"), std::string("70"));
}

TEST(console_group_cancel_changes_nothing) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n9\n2\n5\ny\n5\n0\n");
    CHECK(has(out, "Cancelled: nothing was changed."));
    CHECK_EQ(db.versions().head(), 8);
    CHECK_EQ(valueOf(db, "25k-0799:DS"), std::string("66"));
}

TEST(console_verify) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n11\n0\n");
    CHECK(has(out, "All 9 versions are intact."));
}

TEST(console_admin_tags) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n12\n2\ny\nv8\nmarks-entered\n0\n");
    CHECK(has(out, "v8 is now called marks-entered"));
    int v = 0;
    CHECK(db.resolve("@marks-entered", v).ok);
    CHECK_EQ(v, 8);
}

TEST(console_import_commands_file) {
    {
        std::ofstream f("exports/test_import.txt");
        f << "# a comment\nSET a 1\nSET b\nDEL zz\nSET c 3\n";
    }
    ChronoDB db;
    const std::string out = run(db, "n\n\n12\n3\nexports/test_import.txt\n0\n");
    CHECK(has(out, "2 commands ok, 2 errors. Head moved from v0 to v2."));
    CHECK(has(out, "line 3: wrong number of arguments"));
    CHECK(has(out, "line 4: key not found"));
}

TEST(console_end_of_input_exits_cleanly) {
    ChronoDB db;
    const std::string out = run(db, "y\n");      // input ends at the name question
    CHECK(has(out, "Goodbye."));
    ChronoDB db2;
    const std::string mid = run(db2, "y\n\n2\n1\n");   // ends in the middle of adding a mark
    CHECK(has(mid, "Goodbye."));
    CHECK_EQ(db2.versions().head(), 8);
}

TEST(console_help_from_any_question) {
    ChronoDB db;
    const std::string out = run(db, "y\n\n?\nH\n0\n");
    CHECK(has(out, "1. What is ChronoDB?"));
    CHECK(has(out, "2. How to add data"));
    CHECK(has(out, "3. What each menu item does"));
}
