// ChronoDB command-line REPL (interface layer, scaffolding written at T-00): banner, prompt, one command per line.

#include <exception>
#include <iostream>
#include <string>

#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

namespace {

const char* const BANNER = R"ART(
   ____ _                           ____  ____
  / ___| |__  _ __ ___  _ __   ___ |  _ \| __ )
 | |   | '_ \| '__/ _ \| '_ \ / _ \| | | |  _ \
 | |___| | | | | | (_) | | | | (_) | |_| | |_) |
  \____|_| |_|_|  \___/|_| |_|\___/|____/|____/
)ART";

}  // namespace

int main() {
    ChronoDB db;
    Ansi ansi(true);
    CommandParser parser(db, ansi);

    std::cout << ansi.cyan(BANNER) << '\n'
              << "  a time-travel key-value store that shows its own data structures\n"
              << "  head " << ansi.bold("v" + std::to_string(db.versions().head())) << ansi.dot()
              << db.stats().liveKeys << " keys" << ansi.dot() << "type HELP, or DEMO for the story\n\n";

    std::string line;
    while (true) {
        std::cout << parser.prompt() << std::flush;
        if (!std::getline(std::cin, line)) {   // end of input (Ctrl+D or a piped file)
            std::cout << '\n';
            break;
        }
        bool keepGoing = true;
        try {
            keepGoing = parser.execute(line, std::cout);
        } catch (const std::exception& e) {    // TRD §8: nothing throws past main
            std::cout << ansi.errMark() << " internal error: " << e.what() << '\n';
        } catch (...) {
            std::cout << ansi.errMark() << " internal error\n";
        }
        if (!keepGoing) break;
    }
    return 0;
}
