// ChronoDB command-line REPL (scaffolding, T-00). Reads one command per line until EXIT or end of input.

#include <exception>
#include <iostream>
#include <string>

#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"

int main() {
    ChronoDB db;
    CommandParser parser(db);

    std::cout << "ChronoDB - time-travel key-value store. Type HELP for commands, EXIT to quit.\n";

    std::string line;
    while (true) {
        std::cout << parser.prompt() << std::flush;
        if (!std::getline(std::cin, line)) {   // end of input (Ctrl+D / Ctrl+Z or piped file)
            std::cout << '\n';
            break;
        }
        bool keepGoing = true;
        try {
            keepGoing = parser.execute(line, std::cout);
        } catch (const std::exception& e) {    // TRD §8: nothing throws past main
            std::cout << "ERR internal error: " << e.what() << '\n';
        } catch (...) {
            std::cout << "ERR internal error\n";
        }
        if (!keepGoing) break;
    }
    return 0;
}
