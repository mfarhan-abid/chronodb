#include "chronodb/Demo.h"

#include <fstream>

#include "chronodb/CommandParser.h"

// Story runner (FR-28). Scaffolding written at T-00 (allowed by CLAUDE.md §2).

namespace {

// Returns the text after a directive such as "#SAY", with leading spaces removed.
std::string afterDirective(const std::string& line, std::size_t start, std::size_t directiveLength) {
    std::size_t i = start + directiveLength;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    return line.substr(i);
}

bool startsWith(const std::string& s, std::size_t at, const char* word) {
    return s.compare(at, std::string(word).size(), word) == 0;
}

}  // namespace

Demo::Demo(CommandParser& commandParser, std::istream& keyboardInput)
    : parser(commandParser), keyboard(keyboardInput) {}

bool Demo::run(const std::string& file, std::ostream& out, bool pauses) {
    std::ifstream in(file);
    if (!in) return false;

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);   // Windows line endings
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;                                         // blank line

        if (line[first] == '#') {
            if (startsWith(line, first, "#SCENE")) {
                out << "\n=== " << afterDirective(line, first, 6) << " ===\n";
            } else if (startsWith(line, first, "#SAY")) {
                out << "  \"" << afterDirective(line, first, 4) << "\"\n";
            } else if (startsWith(line, first, "#PAUSE")) {
                if (pauses) {
                    out << "  (press Enter to continue)" << std::flush;
                    std::string ignored;
                    if (!std::getline(keyboard, ignored)) pauses = false;   // no keyboard left: stop pausing
                }
            }
            continue;                                                                     // other # lines: comments
        }

        out << parser.prompt() << line << '\n';
        if (!parser.execute(line, out)) {
            out << "(EXIT at " << file << " line " << lineNo << ": script stopped)\n";
            break;
        }
    }
    return true;
}
