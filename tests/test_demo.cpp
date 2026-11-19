// Story demo smoke test — owner: Farhan (T-28). AC-14 (05_Testing §1, §2).
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

// Example test (pattern only) — the story runs with only the expected errors (TAMPER -> VERIFY, HISTRY typo).
TEST(story_runs_without_unexpected_errors) {
    SKIP("enable when every feature in demo/story.txt is done (T-28)");
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("RUN demo/story.txt", out);   // cwd is the project folder (CTest WORKING_DIRECTORY)
    CHECK(out.str().find("cannot open file") == std::string::npos);
    // TODO(Farhan, T-28): count "ERR " lines and allow only the expected ones.
}
