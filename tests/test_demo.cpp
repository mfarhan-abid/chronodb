// Story demo smoke test — task T-28. AC-14 (05_Testing §1, §2).
#include <fstream>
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

TEST(story_runs_without_unexpected_errors) {
    // Copy the story with PLAY's delay set to 0 so the test does not sleep. cwd is the project folder (CTest).
    std::ifstream in("demo/story.txt");
    CHECK(in.good());
    std::ostringstream fast;
    std::string line;
    while (std::getline(in, line)) fast << (line == "PLAY v1 v9 400" ? std::string("PLAY v1 v9 0") : line) << '\n';
    {
        std::ofstream outFile("exports/test_story.txt");
        outFile << fast.str();
    }
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream out;
    parser.execute("RUN exports/test_story.txt", out);
    const std::string text = out.str();
    // The story turns colour ON, so errors print as the red cross. Exactly the two planned ones may appear.
    CHECK_EQ(count(text, "✖"), 2u);
    CHECK(text.find("version v3 forged") != std::string::npos);              // scene 6: TAMPER caught
    CHECK(text.find("did you mean HISTORY?") != std::string::npos);           // scene 8: the typo
    CHECK(text.find("fix typo") != std::string::npos);                        // scene 5: BLAME shows the message
    CHECK(text.find("shared with v10: 9") != std::string::npos);              // scene 7: UNDO made 0 new nodes
    CHECK(text.find("new: 0") != std::string::npos);
    CHECK_EQ(db.versions().head(), 14);                                       // version numbers match the script
}
