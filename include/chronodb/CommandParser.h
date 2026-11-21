#pragma once
// CommandParser — turns one text line into ChronoDB calls and prints the result (interface layer).
// Contract: TRD §5.10. Scaffolding written at T-00 (allowed by CLAUDE.md §2); Farhan (T-14) owns it from now on.
// Only the interface layer touches std::cin / std::cout (TRD §2).

#include <ostream>
#include <string>

#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/Trace.h"

class CommandParser {
public:
    /// Binds the parser to a database and the colour helper. O(1).
    CommandParser(ChronoDB& database, Ansi& colours);

    /// Runs one command line, printing results/errors to out. Returns false on EXIT. O(cost of the command).
    bool execute(const std::string& line, std::ostream& out);

    /// Smart prompt: "chronodb[v12 · tag:final]> " or "chronodb[v12 · tx 3 staged]> " (PRD §11). O(buckets of the tag table).
    std::string prompt() const;

private:
    /// TRACE ON sink: turns core events into TRACE lines (FR-16). Owner: Hamza (T-17).
    class CliTrace : public TraceSink {
    public:
        void on(const TraceEvent& event) override;
        std::ostream* out = nullptr;
        const Ansi* ansi = nullptr;
        int copies = 0;                 // running "#n" counter, reset after each DONE
    };

    /// RUN file: echoes and executes each line (#SCENE / #SAY printed as narration). O(lines + their cost).
    void runScript(const std::string& file, std::ostream& out);

    ChronoDB& db;
    Ansi& ansi;
    CliTrace traceSink;
    bool inTransaction = false;     // tracked from BEGIN/COMMIT/ABORT results
    int runDepth = 0;               // guards against scripts that RUN themselves
};
