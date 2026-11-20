// PLAY tests — task T-19. AC-18 (05_Testing §2).
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

namespace {
std::size_t count(const std::string& text, const std::string& needle) {
    std::size_t n = 0;
    for (std::size_t at = text.find(needle); at != std::string::npos; at = text.find(needle, at + 1)) ++n;
    return n;
}
}  // namespace

TEST(database_unchanged) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("SET a 1", out);
    parser.execute("SET b 2", out);
    const int headBefore = db.versions().head();
    const std::size_t nodesBefore = db.stats().nodesAllocated;
    parser.execute("PLAY v1 v2 0", out);
    CHECK_EQ(db.versions().head(), headBefore);
    CHECK_EQ(db.stats().nodesAllocated, nodesBefore);
}

TEST(frame_count) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored, out;
    for (int i = 0; i < 6; ++i) parser.execute("SET k" + std::to_string(i) + " x", ignored);
    parser.execute("PLAY v2 v5 0", out);
    CHECK_EQ(count(out.str(), "frame "), 4u);          // B - A + 1
    CHECK(out.str().find("frame 4/4  v5") != std::string::npos);
}

TEST(plays_backwards_when_a_gt_b) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored, out;
    for (int i = 0; i < 3; ++i) parser.execute("SET k" + std::to_string(i) + " x", ignored);
    parser.execute("PLAY v3 v1 0", out);
    const std::string s = out.str();
    CHECK(s.find("frame 1/3  v3") != std::string::npos);
    CHECK(s.find("frame 3/3  v1") != std::string::npos);
}
