// End-to-end CLI tests through CommandParser — T-14 (core rows), T-27 (did-you-mean). AC-13, AC-24 (05_Testing §2).
// Golden-text style: COLOR OFF and a fixed CLOCK, comparing exact output.
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

namespace {

// Runs setup lines silently, then returns exactly what `command` prints.
std::string run(ChronoDB& db, const char* const* setup, std::size_t n, const std::string& command) {
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored;
    parser.execute("CLOCK \"2026-11-20 09:00\"", ignored);
    for (std::size_t i = 0; i < n; ++i) parser.execute(setup[i], ignored);
    std::ostringstream out;
    CHECK(parser.execute(command, out));             // never exits, never crashes
    return out.str();
}

std::string run(const std::string& command) {
    ChronoDB db;
    return run(db, nullptr, 0, command);
}

const char* const THREE[] = {"SET a 1", "SET b 2", "SET a 3"};   // v1..v3

}  // namespace

TEST(unknown_command_nothing_close) {
    CHECK_EQ(run("XYZZY"), std::string("ERR unknown command. Type HELP.\n"));
}

TEST(version_does_not_exist) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "GET a @v99"), std::string("ERR version v99 does not exist (head is v3). Try LOG.\n"));
}

TEST(no_such_tag) {
    CHECK_EQ(run("GET a @final"), std::string("ERR no tag 'final'. Try TAGS.\n"));
}

TEST(no_version_before_time) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "GET a @\"2026-11-20 08:00\""),
             std::string("ERR no version at or before 2026-11-20 08:00 (v1 is 2026-11-20 09:01)\n"));
}

TEST(time_query_reads_the_past) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "GET a @\"2026-11-20 09:02\""), std::string("1\n"));
}

TEST(get_missing_nil) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "GET zzz"), std::string("(nil)\n"));
    ChronoDB db2;
    CHECK_EQ(run(db2, THREE, 3, "GET a @v0"), std::string("(nil)\n"));
}

TEST(del_missing_no_version) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "DEL ghost"), std::string("ERR key not found\n"));
    CHECK_EQ(db.versions().head(), 3);
}

TEST(set_same_value_new_version) {
    ChronoDB db;
    const char* const setup[] = {"SET a 1"};
    CHECK_EQ(run(db, setup, 1, "SET a 1"), std::string("OK v2 created\n"));   // D-08
}

TEST(range_lo_gt_hi) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "RANGE z a"), std::string("(empty)\n"));
}

TEST(diff_same_version) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "DIFF v2 v2"),
             std::string("no differences\nstats: visited 0 of 2 + 2 nodes | skipped 1 shared subtree\n"));
}

TEST(diff_lists_changes) {
    ChronoDB db;
    const std::string out = run(db, THREE, 3, "DIFF v1 v3");
    CHECK(out.find("~ a   1 -> 3\n") != std::string::npos);
    CHECK(out.find("+ b   2\n") != std::string::npos);
}

TEST(rollback_v0) {
    ChronoDB db;
    CHECK_EQ(run(db, THREE, 3, "ROLLBACK v0"), std::string("OK v4 created = state of v0 (0 new nodes)\n"));
    CHECK_EQ(db.stats().liveKeys, 0u);
}

TEST(commit_abort_without_begin) {
    CHECK_EQ(run("COMMIT"), std::string("ERR no open transaction\n"));
    CHECK_EQ(run("ABORT"), std::string("ERR no open transaction\n"));
}

TEST(nested_begin) {
    ChronoDB db;
    const char* const setup[] = {"BEGIN"};
    CHECK_EQ(run(db, setup, 1, "BEGIN"), std::string("ERR nested transactions are not supported\n"));
}

TEST(commit_nothing) {
    ChronoDB db;
    const char* const setup[] = {"BEGIN"};
    CHECK_EQ(run(db, setup, 1, "COMMIT"), std::string("OK nothing to commit\n"));
}

TEST(refused_inside_txn) {
    ChronoDB db;
    const char* const setup[] = {"SET a 1", "BEGIN"};
    CHECK_EQ(run(db, setup, 2, "ROLLBACK v0"), std::string("ERR finish the transaction first\n"));
}

TEST(nothing_to_undo_redo) {
    CHECK_EQ(run("UNDO"), std::string("ERR nothing to undo\n"));
    CHECK_EQ(run("REDO"), std::string("ERR nothing to redo\n"));
}

TEST(tag_exists) {
    ChronoDB db;
    const char* const setup[] = {"SET a 1", "TAG v1 final"};
    CHECK_EQ(run(db, setup, 2, "TAG v1 final"), std::string("ERR tag exists (use --force)\n"));
}

TEST(empty_db_history_blame) {
    CHECK_EQ(run("HISTORY a"), std::string("no history\n"));
    CHECK_EQ(run("BLAME a"), std::string("ERR no history\n"));
    CHECK_EQ(run("KEYS"), std::string("(empty)\n"));
}

TEST(wrong_argument_count) {
    CHECK_EQ(run("SET a"), std::string("ERR wrong number of arguments. Usage: SET key value  (HELP SET)\n"));
}

TEST(malformed_version) {
    CHECK_EQ(run("DIFF vx v1"),
             std::string("ERR malformed version reference 'vx' (use vN, @vN, @tag, @\"YYYY-MM-DD HH:MM\" or @head)\n"));
}

TEST(prompt_shows_tag_and_staged) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored;
    parser.execute("SET a 1", ignored);
    parser.execute("TAG v1 final", ignored);
    CHECK_EQ(parser.prompt(), std::string("chronodb[v1 | tag:final]> "));
    parser.execute("BEGIN", ignored);
    parser.execute("SET b 2", ignored);
    CHECK_EQ(parser.prompt(), std::string("chronodb[v1 | tag:final | tx 1 staged]> "));
}

TEST(long_key_10000) {
    ChronoDB db;
    const std::string key(10000, 'k');
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("SET " + key + " v", out);
    std::ostringstream get;
    parser.execute("GET " + key, get);
    CHECK_EQ(get.str(), std::string("v\n"));
}

TEST(color_off_has_no_escape_chars) {
    ChronoDB db;
    const std::string out = run(db, THREE, 3, "DIFF v1 v3");
    CHECK(out.find('\x1b') == std::string::npos);
}

TEST(tree_through_cli) {
    ChronoDB db;
    const char* const setup[] = {"SET b x", "SET a x", "SET c x"};
    CHECK_EQ(run(db, setup, 3, "TREE @v3 --compare v2"), std::string(
        "    /-- c (h1, bf 0) NEW\n"
        "b (h2, bf 0) NEW\n"
        "    \\-- a (h1, bf 0)\n"
        "new: 2 | shared with v2: 1\n"));
    CHECK_EQ(run("TREE"), std::string("(empty tree)\n"));
}

// TODO(T-18..T-27): TREE/TRACE/EXPORT/PLAY/VERIFY/TAMPER rows and did_you_mean_cases (AC-24) when those land.

// ---------- T-27 did-you-mean (AC-24) ----------
TEST(did_you_mean_cases) {
    CHECK_EQ(run("HISTRY a"), std::string("ERR unknown command 'HISTRY' — did you mean HISTORY?\n"));
    CHECK_EQ(run("dif v1 v2"), std::string("ERR unknown command 'dif' — did you mean DIFF?\n"));
    CHECK_EQ(run("XYZZY"), std::string("ERR unknown command. Type HELP.\n"));
}

// ---------- T-24 tags in TAGS, LOG and the prompt ----------
TEST(tags_listed_and_shown_in_log) {
    ChronoDB db;
    const char* const setup[] = {"SET a 1", "TAG v1 first"};
    CHECK_EQ(run(db, setup, 2, "TAGS"), std::string("first -> v1\n"));
    ChronoDB db2;
    const std::string log = run(db2, setup, 2, "LOG");
    CHECK(log.find("\"SET a\"  [first]") != std::string::npos);
}

// ---------- GUI-01 cleanup ----------
TEST(branch_commands_removed) {
    CHECK(run("BRANCHES").find("unknown command") != std::string::npos);
    CHECK(run("BRANCH x").find("unknown command") != std::string::npos);
    CHECK(run("LOG --graph").find("wrong number of arguments") != std::string::npos);
}

TEST(singular_counts) {
    ChronoDB db;
    const char* const setup[] = {"SET a 1", "BEGIN", "SET b 2"};
    CHECK_EQ(run(db, setup, 3, "ABORT"), std::string("OK transaction aborted: 1 staged change dropped, nothing changed\n"));
    ChronoDB db2;
    const char* const setup2[] = {"BEGIN", "SET b 2"};
    CHECK_EQ(run(db2, setup2, 2, "COMMIT"), std::string("OK v1 created (1 change in one version)\n"));
}
