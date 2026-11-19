// End-to-end CLI tests through CommandParser — owner: Farhan (T-13). AC-13 (05_Testing §2).
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

// Example test (pattern only) — PRD §14 row "Unknown command": prints ERR and keeps running.
// This one runs now: the tokenizer and argument checks are already written.
TEST(unknown_command_prints_err) {
    ChronoDB db;
    CommandParser parser(db);
    std::ostringstream out;
    CHECK(parser.execute("FLY away", out));               // true = program keeps running
    CHECK_EQ(out.str().rfind("ERR", 0), std::string::size_type(0));
}

// TODO(Farhan, T-13): one test per PRD §14 row, e.g.:
//   get_nonexistent_version_err       (ERR version vN does not exist (head is vH))
//   get_absent_key_nil
//   del_absent_key_err_no_new_version
//   set_same_value_creates_version    (D-08)
//   range_lo_gt_hi_empty
//   diff_same_version_no_differences
//   rollback_v0_empty_head
//   commit_abort_without_begin_err
//   nested_begin_err
//   commit_nothing_to_commit
//   rollback_inside_txn_err
//   wrong_argument_count_err
//   malformed_version_err             (@vx, v-1)
//   empty_db_get_range_history_blame
//   very_long_key_10000_chars
//   run_demo_script_completes         (AC-14: RUN demo/student_marks.txt; cwd is the project folder)
