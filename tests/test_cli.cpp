// End-to-end CLI tests through CommandParser — owner: Farhan (T-14, T-27). AC-13, AC-24 (05_Testing §2).
// Golden-text style: COLOR OFF (and CLOCK fixed once T-08 is done), compare exact output.
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

// Example test (pattern only) — PRD §14 "Unknown command, nothing close". Runs now: the parser is written.
TEST(unknown_command_nothing_close) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    CHECK(parser.execute("XYZZY", out));                  // true = program keeps running
    CHECK_EQ(out.str(), std::string("ERR unknown command. Type HELP.\n"));
}

// TODO(Farhan, T-14/T-27): one test per PRD §14 row, e.g.:
//   version_does_not_exist / no_such_tag / no_version_before_time / get_missing_nil / del_missing_no_version
//   set_same_value_new_version / range_lo_gt_hi / diff_same_version / rollback_v0 / commit_abort_without_begin
//   nested_begin / commit_nothing / refused_inside_txn / nothing_to_undo_redo / tag_exists / tree_empty
//   export_unwritable / play_backwards / keys_star / verify_clean / tamper_release_build / long_key_10000
//   did_you_mean_cases (AC-24: HISTRY -> HISTORY, DIF -> DIFF, XYZZY -> none) / color_off_has_no_escape_chars
