// PLAY tests — owner: Hamza (T-19). AC-18 (05_Testing §2).
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

// Example test (pattern only) — PLAY with delay 0 leaves the database unchanged.
TEST(database_unchanged) {
    SKIP("enable when T-14 and T-19 are done");
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("SET a 1", out);
    parser.execute("SET b 2", out);
    const int headBefore = db.versions().head();
    parser.execute("PLAY v1 v2 0", out);
    CHECK_EQ(db.versions().head(), headBefore);
}

// TODO(Hamza, T-19): write these yourself:
//   frame_count (B - A + 1 frames) / plays_backwards_when_a_gt_b
