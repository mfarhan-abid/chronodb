// chronodb — the console program (interface layer).
//   ./chronodb             the friendly menu (ConsoleApp, CON-03)
//   ./chronodb --plain     the menu without colours or screen clearing
//   ./chronodb --commands  the original command line (CommandParser) for experts and the viva

#include <exception>
#include <iostream>
#include <string>

#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"
#include "chronodb/ConsoleApp.h"

namespace {

const char* const BANNER = R"ART(
   ____ _                           ____  ____
  / ___| |__  _ __ ___  _ __   ___ |  _ \| __ )
 | |   | '_ \| '__/ _ \| '_ \ / _ \| | | |  _ \
 | |___| | | | | | (_) | | | | (_) | |_| | |_) |
  \____|_| |_|_|  \___/|_| |_|\___/|____/|____/
)ART";

}  // namespace

int main(int argc, char** argv) {
    bool commands = false, plain = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--commands") commands = true;
        else if (a == "--plain") plain = true;
    }
    ChronoDB db;
    if (!commands) {
        console::ConsoleApp app(db, std::cin, std::cout, plain);
        return app.run();
    }
    Ansi ansi(!plain);
    CommandParser parser(db, ansi);

    std::cout << ansi.cyan(BANNER) << '\n'
              << "  a time-travel key-value store that shows its own data structures\n"
              << "  head " << ansi.bold("v" + std::to_string(db.versions().head())) << ansi.dot()
              << db.stats().liveKeys << " keys" << ansi.dot() << "type HELP for the commands\n\n";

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
