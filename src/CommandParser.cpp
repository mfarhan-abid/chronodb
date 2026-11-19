#include "chronodb/CommandParser.h"

#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

// Scaffolding written at T-00 (allowed by CLAUDE.md §2): tokenizer, argument checks, HELP, RUN, printing.
// All database work is delegated to ChronoDB. No std containers are used here: tokens live in a fixed array.

namespace {

const int MAX_TOKENS = 16;
const int MAX_RUN_DEPTH = 8;

struct Tokens {
    std::string items[MAX_TOKENS];
    int count = 0;
};

struct CommandInfo {
    const char* name;
    int minArgs;
    int maxArgs;
    const char* usage;
    const char* help;
};

const CommandInfo COMMANDS[] = {
    {"SET",      2, 2, "SET key value",       "store value for key in a new version"},
    {"GET",      1, 2, "GET key [@vN]",       "value at head (fast path) or at version N"},
    {"DEL",      1, 1, "DEL key",             "mark key deleted in a new version"},
    {"RANGE",    2, 3, "RANGE lo hi [@vN]",   "live keys with lo <= key <= hi, in key order"},
    {"DIFF",     2, 2, "DIFF vA vB",          "keys added, removed and changed from vA to vB"},
    {"ROLLBACK", 1, 1, "ROLLBACK vN",         "new head version with the state of vN (nothing is erased)"},
    {"BEGIN",    0, 0, "BEGIN",               "start a transaction"},
    {"COMMIT",   0, 1, "COMMIT [\"message\"]", "apply staged changes as ONE new version"},
    {"ABORT",    0, 0, "ABORT",               "discard staged changes"},
    {"HISTORY",  1, 1, "HISTORY key",         "every value key has held, oldest first"},
    {"BLAME",    1, 1, "BLAME key",           "who last changed key, when, and why"},
    {"AUTHOR",   1, 1, "AUTHOR name",         "author recorded on following versions"},
    {"LOG",      0, 0, "LOG",                 "list all versions"},
    {"STATS",    0, 0, "STATS",               "versions, keys at head, tree nodes allocated"},
    {"RUN",      1, 1, "RUN file",            "execute commands from a text file (# starts a comment)"},
    {"HELP",     0, 0, "HELP",                "show this list"},
    {"EXIT",     0, 0, "EXIT",                "quit (inside a RUN file: stop that file)"},
};

bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

std::string toUpper(const std::string& s) {
    std::string r = s;
    for (char& c : r) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    }
    return r;
}

// Splits a line into tokens. "double quotes" group words; inside quotes \" and \\ are escapes.
// A line whose first non-space character is '#' is a comment (0 tokens).
// Returns false and sets err for an unterminated quote or too many tokens.
bool tokenize(const std::string& line, Tokens& t, std::string& err) {
    t.count = 0;
    std::size_t i = 0;
    const std::size_t n = line.size();
    while (true) {
        while (i < n && isSpace(line[i])) ++i;
        if (i >= n) return true;
        if (t.count == 0 && line[i] == '#') return true;
        if (t.count == MAX_TOKENS) {
            err = "ERR too many arguments (type HELP)";
            return false;
        }
        std::string tok;
        if (line[i] == '"') {
            ++i;
            bool closed = false;
            while (i < n) {
                const char c = line[i++];
                if (c == '\\' && i < n && (line[i] == '"' || line[i] == '\\')) {
                    tok += line[i++];
                } else if (c == '"') {
                    closed = true;
                    break;
                } else {
                    tok += c;
                }
            }
            if (!closed) {
                err = "ERR unterminated quote";
                return false;
            }
            if (i < n && !isSpace(line[i])) {
                err = "ERR expected a space after a closing quote";
                return false;
            }
        } else {
            while (i < n && !isSpace(line[i])) tok += line[i++];
        }
        t.items[t.count++] = tok;
    }
}

const CommandInfo* findCommand(const std::string& upperName) {
    for (const CommandInfo& c : COMMANDS) {
        if (upperName == c.name) return &c;
    }
    return nullptr;
}

// Parses "vN" or "@vN" ('v' case-insensitive). With requireAt only "@vN" is accepted.
// N is 1..9 decimal digits, so negative numbers and overflow are rejected as malformed.
bool parseVersion(const std::string& s, bool requireAt, int& v) {
    std::size_t i = 0;
    if (i < s.size() && s[i] == '@') {
        ++i;
    } else if (requireAt) {
        return false;
    }
    if (i < s.size() && (s[i] == 'v' || s[i] == 'V')) {
        ++i;
    } else {
        return false;
    }
    const std::size_t digits = s.size() - i;
    if (digits == 0 || digits > 9) return false;
    int value = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
    }
    v = value;
    return true;
}

std::string badVersion(const std::string& s, bool requireAt) {
    return std::string("ERR malformed version '") + s + "' (expected " + (requireAt ? "@vN, e.g. @v3" : "vN, e.g. v3") + ")";
}

void printStatus(std::ostream& out, const Status& st) {
    if (!st.message.empty()) {
        out << st.message << '\n';
    } else {
        out << (st.ok ? "OK" : "ERR unknown error") << '\n';
    }
}

std::string formatTime(long long seconds) {
    const std::time_t t = static_cast<std::time_t>(seconds);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream os;
    os << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return os.str();
}

void printHelp(std::ostream& out) {
    out << "Commands (names are case-insensitive; keys and values are case-sensitive;\n"
           "use \"double quotes\" for values or messages with spaces):\n";
    for (const CommandInfo& c : COMMANDS) {
        out << "  " << std::left << std::setw(22) << c.usage << c.help << '\n';
    }
}

}  // namespace

CommandParser::CommandParser(ChronoDB& database) : db(database) {}

std::string CommandParser::prompt() const {
    return "chronodb[v" + std::to_string(db.head()) + (inTransaction ? "*" : "") + "]> ";
}

bool CommandParser::execute(const std::string& line, std::ostream& out) {
    Tokens t;
    std::string err;
    if (!tokenize(line, t, err)) {
        out << err << '\n';
        return true;
    }
    if (t.count == 0) return true;   // blank line or comment

    const std::string cmd = toUpper(t.items[0]);
    const CommandInfo* info = findCommand(cmd);
    if (info == nullptr) {
        out << "ERR unknown command '" << t.items[0] << "' (type HELP for the list)\n";
        return true;
    }
    const int argc = t.count - 1;
    if (argc < info->minArgs || argc > info->maxArgs) {
        out << "ERR wrong number of arguments; usage: " << info->usage << " (type HELP)\n";
        return true;
    }
    const std::string* a = t.items + 1;   // a[0..argc-1] are the arguments

    if (cmd == "SET") {
        printStatus(out, db.set(a[0], a[1]));
    } else if (cmd == "GET") {
        std::string value;
        if (argc == 1) {
            out << (db.get(a[0], value) ? value : std::string("(nil)")) << '\n';
        } else {
            int v = 0;
            if (!parseVersion(a[1], true, v)) {
                out << badVersion(a[1], true) << '\n';
                return true;
            }
            bool found = false;
            const Status st = db.getAt(a[0], v, value, found);
            if (!st.ok) printStatus(out, st);
            else out << (found ? value : std::string("(nil)")) << '\n';
        }
    } else if (cmd == "DEL") {
        printStatus(out, db.del(a[0]));
    } else if (cmd == "RANGE") {
        int v = -1;   // -1 = head
        if (argc == 3 && !parseVersion(a[2], true, v)) {
            out << badVersion(a[2], true) << '\n';
            return true;
        }
        DynamicArray<KeyValue> rows;
        const Status st = db.range(a[0], a[1], v, rows);
        if (!st.ok) {
            printStatus(out, st);
        } else if (rows.empty()) {
            out << "(empty)\n";
        } else {
            for (std::size_t i = 0; i < rows.size(); ++i) out << rows[i].key << " = " << rows[i].value << '\n';
        }
    } else if (cmd == "DIFF") {
        int va = 0, vb = 0;
        if (!parseVersion(a[0], false, va)) { out << badVersion(a[0], false) << '\n'; return true; }
        if (!parseVersion(a[1], false, vb)) { out << badVersion(a[1], false) << '\n'; return true; }
        DynamicArray<Change> changes;
        const Status st = db.diff(va, vb, changes);
        if (!st.ok) {
            printStatus(out, st);
        } else if (changes.empty()) {
            out << "no differences\n";
        } else {
            for (std::size_t i = 0; i < changes.size(); ++i) {
                const Change& c = changes[i];
                switch (c.kind) {
                    case Change::ADDED:   out << "added   " << c.key << " = " << c.newValue << '\n'; break;
                    case Change::REMOVED: out << "removed " << c.key << " (was " << c.oldValue << ")\n"; break;
                    case Change::CHANGED: out << "changed " << c.key << ": " << c.oldValue << " -> " << c.newValue << '\n'; break;
                }
            }
        }
    } else if (cmd == "ROLLBACK") {
        int v = 0;
        if (!parseVersion(a[0], false, v)) { out << badVersion(a[0], false) << '\n'; return true; }
        printStatus(out, db.rollback(v));
    } else if (cmd == "BEGIN") {
        const Status st = db.begin();
        if (st.ok) inTransaction = true;
        printStatus(out, st);
    } else if (cmd == "COMMIT") {
        const Status st = db.commit(argc == 1 ? a[0] : std::string());
        if (st.ok) inTransaction = false;
        printStatus(out, st);
    } else if (cmd == "ABORT") {
        const Status st = db.abort();
        if (st.ok) inTransaction = false;
        printStatus(out, st);
    } else if (cmd == "HISTORY") {
        DynamicArray<ChangeEvent> events;
        const Status st = db.history(a[0], events);
        if (!st.ok) {
            printStatus(out, st);
        } else if (events.empty()) {
            out << "no history\n";
        } else {
            for (std::size_t i = 0; i < events.size(); ++i) {
                const ChangeEvent& e = events[i];
                out << "v" << e.version << ": " << (e.deleted ? std::string("(deleted)") : e.value) << '\n';
            }
        }
    } else if (cmd == "BLAME") {
        ChangeEvent ev{0, "", false};
        VersionInfo vi{nullptr, "", "", 0};
        const Status st = db.blame(a[0], ev, vi);
        if (!st.ok) {
            printStatus(out, st);   // includes "no history" for a key that was never changed
        } else {
            out << "v" << ev.version << " by " << vi.author << " at " << formatTime(vi.timestamp)
                << ": \"" << vi.message << "\" -> " << (ev.deleted ? std::string("(deleted)") : ev.value) << '\n';
        }
    } else if (cmd == "AUTHOR") {
        db.setAuthor(a[0]);
        out << "author = " << a[0] << '\n';
    } else if (cmd == "LOG") {
        const int h = db.head();
        for (int v = 0; v <= h; ++v) {
            const VersionInfo& vi = db.versionInfo(v);
            out << "v" << std::left << std::setw(5) << v << formatTime(vi.timestamp) << "  "
                << std::setw(12) << vi.author << " \"" << vi.message << "\"\n";
        }
    } else if (cmd == "STATS") {
        out << "versions:        " << (db.head() + 1) << '\n'
            << "keys at head:    " << db.keyCount() << '\n'
            << "nodes allocated: " << db.nodeCount() << '\n';
    } else if (cmd == "RUN") {
        runFile(a[0], out);
    } else if (cmd == "HELP") {
        printHelp(out);
    } else if (cmd == "EXIT") {
        return false;
    }
    return true;
}

void CommandParser::runFile(const std::string& path, std::ostream& out) {
    if (runDepth >= MAX_RUN_DEPTH) {
        out << "ERR RUN nested too deeply (limit " << MAX_RUN_DEPTH << ")\n";
        return;
    }
    std::ifstream in(path);
    if (!in) {
        out << "ERR cannot open file '" << path << "'\n";
        return;
    }
    ++runDepth;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);   // Windows line endings
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) {   // blank line: keep the spacing of the script
            out << '\n';
            continue;
        }
        if (line[first] == '#') {           // comment: echo as narration for the demo
            out << line << '\n';
            continue;
        }
        out << prompt() << line << '\n';
        if (!execute(line, out)) {
            out << "(EXIT at " << path << " line " << lineNo << ": script stopped)\n";
            break;
        }
    }
    --runDepth;
    out << "-- end of " << path << " --\n";
}
