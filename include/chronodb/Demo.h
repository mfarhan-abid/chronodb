#pragma once
// Demo — runs a story file (FR-28): #SCENE prints a title, #SAY prints narration, #PAUSE waits for Enter,
// other '#' lines are comments, every other line is echoed after the prompt and executed.
// Scaffolding written at T-00 (allowed by CLAUDE.md §2); story content is T-28 (Farhan + all).

#include <istream>
#include <ostream>
#include <string>

class CommandParser;

class Demo {
public:
    /// Binds the runner to a parser and to the stream used to wait for Enter. O(1).
    Demo(CommandParser& parser, std::istream& keyboard);

    /// Runs file; pauses only if pauses is true. False if the file cannot be opened. O(lines + cost of commands).
    bool run(const std::string& file, std::ostream& out, bool pauses);

private:
    CommandParser& parser;
    std::istream& keyboard;
};
