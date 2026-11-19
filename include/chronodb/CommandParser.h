#pragma once
// CommandParser — turns one text line into a ChronoDB call and prints the result.
// Contract: TRD §5.8. Scaffolding written at T-00; Farhan (T-13) owns it from now on.
// Only this class and main.cpp do I/O (TRD §2).

#include <ostream>
#include <string>

#include "chronodb/ChronoDB.h"

class CommandParser {
public:
    /// Binds the parser to a database. O(1).
    explicit CommandParser(ChronoDB& database);

    /// Runs one command line, printing results/errors to out. Returns false on EXIT. O(cost of the command).
    bool execute(const std::string& line, std::ostream& out);

    /// The REPL prompt: "chronodb[vN]> ", or "chronodb[vN*]> " while a transaction is open (PRD §11). O(1).
    /// Added at T-00 so main.cpp does not need to know about transactions.
    std::string prompt() const;

private:
    /// RUN file: executes each line of a file, echoing it after the prompt.
    void runFile(const std::string& path, std::ostream& out);

    ChronoDB& db;
    bool inTransaction = false;     // tracked from BEGIN/COMMIT/ABORT results
    int runDepth = 0;               // guards against RUN files that RUN themselves
};
