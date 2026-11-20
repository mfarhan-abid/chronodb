#include "chronodb/CommandParser.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "chronodb/Demo.h"
#include "chronodb/Exporter.h"
#include "chronodb/HashViz.h"
#include "chronodb/Suggest.h"
#include "chronodb/TreePrinter.h"

// Interface layer, written at T-00 (allowed by CLAUDE.md §2): tokenizer, argument checks, version-reference
// syntax, HELP, COLOR, TRACE wiring, RUN/DEMO, and printing. Every database operation goes through ChronoDB.
// No std containers: tokens live in a fixed array, lists come back in our DynamicArray.

namespace {

const int MAX_TOKENS = 16;
const int MAX_RUN_DEPTH = 8;
const char* const DEFAULT_STORY = "demo/story.txt";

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
    const char* example;
};

const CommandInfo COMMANDS[] = {
    {"SET",      2, 2, "SET key value",                  "store value for key in a new version",                        "SET 25k-0799:DS 66"},
    {"GET",      1, 2, "GET key [@ref]",                 "value at head (hash fast path) or at a version, tag or time", "GET 25k-0799:DS @\"2026-11-20 18:00\""},
    {"DEL",      1, 1, "DEL key",                        "mark key deleted (tombstone) in a new version",               "DEL 99k-0000:DS"},
    {"RANGE",    2, 3, "RANGE lo hi [@ref]",             "live keys with lo <= key <= hi, in key order",                "RANGE 25k-0000 25k-9999 @v8"},
    {"KEYS",     0, 1, "KEYS [prefix*]",                 "live keys that start with prefix, in order",                  "KEYS 25k-07*"},
    {"DIFF",     2, 2, "DIFF refA refB",                 "keys added (+), removed (-) and changed (~) from A to B",     "DIFF @marks-entered @head"},
    {"ROLLBACK", 1, 1, "ROLLBACK ref",                   "new head version equal to ref (nothing is erased)",           "ROLLBACK @marks-entered"},
    {"UNDO",     0, 0, "UNDO",                           "back to the state before the last change (a new version)",   "UNDO"},
    {"REDO",     0, 0, "REDO",                           "re-apply the last undone change (a new version)",            "REDO"},
    {"BEGIN",    0, 0, "BEGIN",                          "start a transaction",                                         "BEGIN"},
    {"COMMIT",   0, 1, "COMMIT [\"message\"]",           "apply the staged changes as ONE new version",                 "COMMIT \"Re-checked 25k-0455\""},
    {"ABORT",    0, 0, "ABORT",                          "discard the staged changes",                                  "ABORT"},
    {"HISTORY",  1, 1, "HISTORY key",                    "timeline of every value key has held",                        "HISTORY 25k-0799:DS"},
    {"BLAME",    1, 1, "BLAME key",                      "who last changed key, when, and why",                         "BLAME 25k-0799:DS"},
    {"AUTHOR",   1, 1, "AUTHOR name",                    "author recorded on later versions",                           "AUTHOR prof_khan"},
    {"LOG",      0, 1, "LOG [--graph]",                  "list versions: number, tags, author, time, message",          "LOG --graph"},
    {"TAG",      2, 3, "TAG ref name [--force]",         "give a version a name",                                       "TAG v8 marks-entered"},
    {"TAGS",     0, 0, "TAGS",                           "list all tags",                                               "TAGS"},
    {"CLOCK",    1, 1, "CLOCK \"YYYY-MM-DD HH:MM\" | REAL", "fix the simulated clock, or go back to real time",         "CLOCK \"2026-11-20 09:00\""},
    {"TREE",     0, 3, "TREE [@ref] [--compare ref]",    "draw the AVL tree; --compare shows new vs shared nodes",      "TREE @v9 --compare v8"},
    {"TRACE",    1, 1, "TRACE ON|OFF",                   "print every step of SET and DEL",                             "TRACE ON"},
    {"EXPORT",   2, 3, "EXPORT refA [refB] file.dot|file.html", "write a picture of one or two versions",               "EXPORT v8 v9 exports/sharing.html"},
    {"PLAY",     2, 3, "PLAY refA refB [delay_ms]",      "redraw the tree for each version from A to B",                "PLAY v1 v9 400"},
    {"HASHVIZ",  0, 0, "HASHVIZ",                        "draw the hash table's buckets and chains",                    "HASHVIZ"},
    {"STATS",    0, 0, "STATS",                          "memory meter: path copying vs copy-everything",               "STATS"},
    {"VERIFY",   0, 1, "VERIFY [ref|ALL]",               "check the Merkle seals (tamper-evident history)",             "VERIFY ALL"},
    {"TAMPER",   3, 3, "TAMPER key value @ref",          "(demo builds only) forge an old version",                     "TAMPER 25k-0580:DS 40 @v3"},
    {"COLOR",    1, 1, "COLOR ON|OFF",                   "turn colours and symbols on or off",                          "COLOR OFF"},
    {"RUN",      1, 1, "RUN file",                       "run commands from a file, without pauses",                    "RUN demo/quick.txt"},
    {"DEMO",     0, 1, "DEMO [file]",                    "guided story with pauses (default demo/story.txt)",           "DEMO"},
    {"BRANCH",   1, 2, "BRANCH name [@ref]",             "(stretch) start a new line of history",                       "BRANCH retake @v8"},
    {"CHECKOUT", 1, 1, "CHECKOUT name",                  "(stretch) switch to a branch",                                "CHECKOUT retake"},
    {"BRANCHES", 0, 0, "BRANCHES",                       "(stretch) list branches",                                     "BRANCHES"},
    {"HELP",     0, 1, "HELP [command]",                 "list commands, or show one command in detail",                "HELP DIFF"},
    {"EXIT",     0, 0, "EXIT",                           "quit (inside RUN/DEMO: stop that file)",                      "EXIT"},
};
const std::size_t COMMAND_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);

const char* const COMMAND_NAMES[] = {
    "SET", "GET", "DEL", "RANGE", "KEYS", "DIFF", "ROLLBACK", "UNDO", "REDO", "BEGIN", "COMMIT", "ABORT",
    "HISTORY", "BLAME", "AUTHOR", "LOG", "TAG", "TAGS", "CLOCK", "TREE", "TRACE", "EXPORT", "PLAY", "HASHVIZ",
    "STATS", "VERIFY", "TAMPER", "COLOR", "RUN", "DEMO", "BRANCH", "CHECKOUT", "BRANCHES", "HELP", "EXIT",
};
static_assert(sizeof(COMMAND_NAMES) / sizeof(COMMAND_NAMES[0]) == sizeof(COMMANDS) / sizeof(COMMANDS[0]),
              "COMMAND_NAMES must list every command");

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

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Reads a double-quoted section starting at line[i] == '"'. \" and \\ are escapes. Advances i past the quote.
bool readQuoted(const std::string& line, std::size_t& i, std::string& tok, std::string& err) {
    ++i;
    while (i < line.size()) {
        const char c = line[i++];
        if (c == '\\' && i < line.size() && (line[i] == '"' || line[i] == '\\')) {
            tok += line[i++];
        } else if (c == '"') {
            if (i < line.size() && !isSpace(line[i])) {
                err = "expected a space after a closing quote";
                return false;
            }
            return true;
        } else {
            tok += c;
        }
    }
    err = "unterminated quote";
    return false;
}

// Splits a line into tokens. "double quotes" group words. @"..." stays ONE token with its quotes, so the facade
// can tell a time reference (@"2026-11-20 18:00") from a tag. A line starting with '#' is a comment (0 tokens).
bool tokenize(const std::string& line, Tokens& t, std::string& err) {
    t.count = 0;
    std::size_t i = 0;
    while (true) {
        while (i < line.size() && isSpace(line[i])) ++i;
        if (i >= line.size()) return true;
        if (t.count == 0 && line[i] == '#') return true;
        if (t.count == MAX_TOKENS) {
            err = "too many arguments. Type HELP.";
            return false;
        }
        std::string tok;
        if (line[i] == '"') {
            if (!readQuoted(line, i, tok, err)) return false;
        } else if (line[i] == '@' && i + 1 < line.size() && line[i + 1] == '"') {
            ++i;
            std::string inner;
            if (!readQuoted(line, i, inner, err)) return false;
            tok = "@\"" + inner + "\"";
        } else {
            while (i < line.size() && !isSpace(line[i])) tok += line[i++];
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

// Syntax check only (existence is checked by ChronoDB::resolve): vN, @vN, @head, @tag, @"time".
// With requireAt, only the '@' forms are accepted (GET/RANGE/TREE/TAMPER optional arguments).
bool looksLikeRef(const std::string& s, bool requireAt) {
    if (s.size() >= 2 && s[0] == '@') return true;
    if (requireAt) return false;
    if (s.size() < 2 || (s[0] != 'v' && s[0] != 'V')) return false;
    if (s.size() > 10) return false;
    for (std::size_t i = 1; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

std::string badRef(const std::string& s) {
    return "malformed version reference '" + s + "' (use vN, @vN, @tag, @\"YYYY-MM-DD HH:MM\" or @head)";
}

std::string formatTime(long long t) {
    if (t == 0) return "----------------";   // v0 (the empty database) has no real time
    return Clock::format(t);
}

// Tags pointing at version v, comma separated (tags table maps name -> version as text).
std::string tagsOf(const HashTable& tags, int v) {
    const std::string wanted = std::to_string(v);
    std::string result;
    for (std::size_t b = 0; b < tags.bucketCount(); ++b) {
        DynamicArray<std::string> names;
        tags.bucketKeys(b, names);
        for (std::size_t i = 0; i < names.size(); ++i) {
            std::string value;
            if (tags.get(names[i], value) && value == wanted) {
                if (!result.empty()) result += ",";
                result += names[i];
            }
        }
    }
    return result;
}

bool parseNonNegative(const std::string& s, long long& out) {
    if (s.empty() || s.size() > 9) return false;
    long long v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10 + (c - '0');
    }
    out = v;
    return true;
}

}  // namespace

CommandParser::CommandParser(ChronoDB& database, Ansi& colours) : db(database), ansi(colours) {
    traceSink.ansi = &ansi;
}

void CommandParser::CliTrace::on(const TraceEvent& event) {
    // Task T-17 (FR-16, D-16): one readable line per step of SET/DEL. The core only sends events; this prints them.
    if (out == nullptr || ansi == nullptr) return;
    std::ostream& o = *out;
    const std::string a = ansi->arrow();
    switch (event.kind) {
        case TraceEvent::COMPARE: break;                                          // shown with the direction
        case TraceEvent::GO_LEFT:  o << "  " << a << " at " << event.key << ": go left\n"; break;
        case TraceEvent::GO_RIGHT: o << "  " << a << " at " << event.key << ": go right\n"; break;
        case TraceEvent::CREATE:
            o << "  " << a << ' ' << ansi->green("create leaf " + event.key) << " (new #" << ++copies << ")\n";
            break;
        case TraceEvent::COPY:
            o << "  " << a << " copy " << event.key << " (new #" << ++copies << ")\n";
            break;
        case TraceEvent::TOMBSTONE:
            o << "  " << a << ' ' << ansi->red("tombstone " + event.key) << " (new #" << ++copies << ")\n";
            break;
        case TraceEvent::IMBALANCE:
            o << "  " << a << ' ' << ansi->yellow("balance factor at " + event.key + " = " +
                                                 (event.balance > 0 ? "+" : "") + std::to_string(event.balance))
              << '\n';
            break;
        case TraceEvent::ROTATE_LL:
        case TraceEvent::ROTATE_RR:
        case TraceEvent::ROTATE_LR:
        case TraceEvent::ROTATE_RL: {
            const char* names[] = {"LL", "RR", "LR", "RL"};
            const int index = static_cast<int>(event.kind) - static_cast<int>(TraceEvent::ROTATE_LL);
            o << "  " << a << ' ' << ansi->yellow(std::string(names[index]) + " rotation at " + event.key) << " ("
              << event.nodesCreated << " new nodes)\n";
            copies += event.nodesCreated;
            break;
        }
        case TraceEvent::DONE:
            o << ansi->okMark() << ' ' << event.nodesCreated << " new nodes, " << event.shared << " shared, height "
              << event.balance << '\n';
            copies = 0;
            break;
    }
}

std::string CommandParser::prompt() const {
    const int head = db.versions().head();
    std::string p = "chronodb[v" + std::to_string(head);
    const std::string tagNames = tagsOf(db.tags(), head);
    if (!tagNames.empty()) p += ansi.dot() + "tag:" + tagNames;
    if (inTransaction) p += ansi.dot() + "tx " + std::to_string(db.stagedCount()) + " staged";
    return p + "]> ";
}

void CommandParser::runScript(const std::string& file, std::ostream& out, bool pauses) {
    if (runDepth >= MAX_RUN_DEPTH) {
        out << ansi.errMark() << " scripts nested too deeply (limit " << MAX_RUN_DEPTH << ")\n";
        return;
    }
    ++runDepth;
    Demo demo(*this, std::cin);
    const bool opened = demo.run(file, out, pauses);
    --runDepth;
    if (!opened) out << ansi.errMark() << " cannot open file '" << file << "'\n";
    else out << ansi.grey("-- end of " + file + " --") << '\n';
}

bool CommandParser::execute(const std::string& line, std::ostream& out) {
    traceSink.out = &out;

    auto fail = [&](const std::string& message) { out << ansi.errMark() << ' ' << message << '\n'; };
    auto report = [&](const Status& st) {
        if (st.ok) out << ansi.okMark() << ' ' << (st.message.empty() ? std::string("done") : st.message) << '\n';
        else fail(st.message.empty() ? std::string("unknown error") : st.message);
    };
    // Resolves a reference to a root; prints the error and returns false if it fails.
    auto rootOfRef = [&](const std::string& ref, int& version, const AVLNode*& root) {
        const Status st = db.resolve(ref, version);
        if (!st.ok) {
            report(st);
            return false;
        }
        root = db.versions().rootOf(version);
        return true;
    };

    Tokens t;
    std::string err;
    if (!tokenize(line, t, err)) {
        fail(err);
        return true;
    }
    if (t.count == 0) return true;   // blank line or comment

    const std::string cmd = toUpper(t.items[0]);
    const CommandInfo* info = findCommand(cmd);
    if (info == nullptr) {
        std::string guess;
        if (suggest::closest(cmd, COMMAND_NAMES, COMMAND_COUNT, guess)) {
            fail("unknown command '" + t.items[0] + "' — did you mean " + guess + "?");
        } else {
            fail("unknown command. Type HELP.");
        }
        return true;
    }
    const int argc = t.count - 1;
    if (argc < info->minArgs || argc > info->maxArgs) {
        fail(std::string("wrong number of arguments. Usage: ") + info->usage + "  (HELP " + info->name + ")");
        return true;
    }
    const std::string* a = t.items + 1;   // a[0..argc-1] are the arguments

    if (cmd == "SET") {
        report(db.set(a[0], a[1]));
    } else if (cmd == "GET") {
        std::string value;
        if (argc == 1) {
            out << (db.get(a[0], value) ? value : std::string("(nil)")) << '\n';
        } else {
            if (!looksLikeRef(a[1], true)) { fail(badRef(a[1])); return true; }
            bool found = false;
            const Status st = db.getAt(a[0], a[1], value, found);
            if (!st.ok) report(st);
            else out << (found ? value : std::string("(nil)")) << '\n';
        }
    } else if (cmd == "DEL") {
        report(db.del(a[0]));
    } else if (cmd == "RANGE" || cmd == "KEYS") {
        DynamicArray<KeyValue> rows;
        Status st{true, ""};
        if (cmd == "RANGE") {
            const std::string ref = argc == 3 ? a[2] : std::string("@head");
            if (!looksLikeRef(ref, true)) { fail(badRef(ref)); return true; }
            st = db.range(a[0], a[1], ref, rows);
        } else {
            std::string prefix = argc == 1 ? a[0] : std::string();
            if (endsWith(prefix, "*")) prefix.erase(prefix.size() - 1);
            st = db.keys(prefix, rows);
        }
        if (!st.ok) report(st);
        else if (rows.empty()) out << "(empty)\n";
        else for (std::size_t i = 0; i < rows.size(); ++i) out << rows[i].key << " = " << rows[i].value << '\n';
    } else if (cmd == "DIFF") {
        if (!looksLikeRef(a[0], false)) { fail(badRef(a[0])); return true; }
        if (!looksLikeRef(a[1], false)) { fail(badRef(a[1])); return true; }
        DynamicArray<Change> changes;
        DiffStats stats{0, 0, 0, 0, 0};
        const Status st = db.diff(a[0], a[1], changes, stats);
        if (!st.ok) { report(st); return true; }
        // Task T-22: + green added, - red removed, ~ yellow changed, then the honest stats line (FR-06).
        if (changes.empty()) out << "no differences\n";
        for (std::size_t i = 0; i < changes.size(); ++i) {
            const Change& c = changes[i];
            switch (c.kind) {
                case Change::ADDED:   out << ansi.green("+ " + c.key + "   " + c.newValue) << '\n'; break;
                case Change::REMOVED: out << ansi.red("- " + c.key + "   " + c.oldValue) << '\n'; break;
                case Change::CHANGED:
                    out << ansi.yellow("~ " + c.key + "   " + c.oldValue + " " + ansi.arrow() + " " + c.newValue) << '\n';
                    break;
            }
        }
        out << ansi.grey("stats: visited " + std::to_string(stats.visited) + " of " + std::to_string(stats.totalA) +
                         " + " + std::to_string(stats.totalB) + " nodes" + ansi.dot() + "skipped " +
                         std::to_string(stats.skippedByPointer + stats.skippedByHash) + " shared subtrees")
            << '\n';
    } else if (cmd == "ROLLBACK") {
        if (!looksLikeRef(a[0], false)) { fail(badRef(a[0])); return true; }
        report(db.rollback(a[0]));
    } else if (cmd == "UNDO") {
        report(db.undo());
    } else if (cmd == "REDO") {
        report(db.redo());
    } else if (cmd == "BEGIN") {
        const Status st = db.begin();
        if (st.ok) inTransaction = true;
        report(st);
    } else if (cmd == "COMMIT") {
        const Status st = db.commit(argc == 1 ? a[0] : std::string());
        inTransaction = false;   // a successful, empty or failed COMMIT always closes the transaction
        report(st);
    } else if (cmd == "ABORT") {
        const Status st = db.abort();
        inTransaction = false;
        report(st);
    } else if (cmd == "HISTORY") {
        DynamicArray<ChangeEvent> events;
        const Status st = db.history(a[0], events);
        if (!st.ok) { report(st); return true; }
        if (events.empty()) out << "no history\n";
        for (std::size_t i = 0; i < events.size(); ++i) {
            const ChangeEvent& e = events[i];
            const VersionInfo& vi = db.versions().info(e.version);
            out << ansi.bold("v" + std::to_string(e.version)) << "  " << formatTime(vi.time) << "  "
                << std::left << std::setw(12) << vi.author << ' '
                << (e.deleted ? ansi.red("(deleted)") : e.value) << "  " << ansi.grey("[" + e.cause + "]") << '\n';
        }
    } else if (cmd == "BLAME") {
        ChangeEvent ev{0, "", false, ""};
        VersionInfo vi{nullptr, "", "", 0, 0, 0, -1, 0, 0};
        const Status st = db.blame(a[0], ev, vi);
        if (!st.ok) { report(st); return true; }
        out << ansi.bold("v" + std::to_string(ev.version)) << " by " << vi.author << " at " << formatTime(vi.time)
            << ": \"" << vi.message << "\" " << ansi.arrow() << ' ' << (ev.deleted ? ansi.red("(deleted)") : ev.value)
            << '\n';
    } else if (cmd == "AUTHOR") {
        db.setAuthor(a[0]);
        out << ansi.okMark() << " author = " << a[0] << '\n';
    } else if (cmd == "LOG") {
        const VersionTable& vt = db.versions();
        if (argc == 1) {
            if (toUpper(a[0]) != "--GRAPH") { fail(std::string("usage: ") + info->usage); return true; }
            // Task T-22 (FR-12): newest first, like git. A filled dot = a version that built new nodes; a hollow dot =
            // a pointer move (ROLLBACK/UNDO/REDO, 0 new nodes). Branch forks come with T-32 (stretch).
            const std::string line = ansi.on() ? "\u2502" : "|";
            for (int v = vt.head(); v >= 0; --v) {
                const VersionInfo& vi = vt.info(v);
                const bool moved = v > 0 && vi.newNodes == 0;
                const std::string dot = ansi.on() ? (moved ? "\u25cb" : "\u25cf") : (moved ? "o" : "*");
                const std::string tagNames = tagsOf(db.tags(), v);
                out << (moved ? ansi.yellow(dot) : ansi.green(dot)) << ' ' << ansi.bold("v" + std::to_string(v))
                    << (tagNames.empty() ? std::string() : " " + ansi.cyan("[" + tagNames + "]")) << "  " << vi.author
                    << "  " << formatTime(vi.time) << "  \"" << vi.message << "\"\n";
                if (v > 0) out << line << '\n';
            }
            return true;
        }
        for (int v = 0; v <= vt.head(); ++v) {
            const VersionInfo& vi = vt.info(v);
            const std::string tagNames = tagsOf(db.tags(), v);
            out << ansi.bold("v" + std::to_string(v)) << std::string(v < 10 ? 4 : (v < 100 ? 3 : 2), ' ')
                << formatTime(vi.time) << "  " << std::left << std::setw(12) << vi.author << " \"" << vi.message << "\""
                << (tagNames.empty() ? std::string() : "  " + ansi.cyan("[" + tagNames + "]")) << '\n';
        }
    } else if (cmd == "TAG") {
        if (!looksLikeRef(a[0], false)) { fail(badRef(a[0])); return true; }
        bool force = false;
        if (argc == 3) {
            if (toUpper(a[2]) != "--FORCE") { fail(std::string("usage: ") + info->usage); return true; }
            force = true;
        }
        report(db.tag(a[0], a[1], force));
    } else if (cmd == "TAGS") {
        const HashTable& tags = db.tags();
        if (tags.size() == 0) out << "(no tags)\n";
        for (std::size_t b = 0; b < tags.bucketCount(); ++b) {
            DynamicArray<std::string> names;
            tags.bucketKeys(b, names);
            for (std::size_t i = 0; i < names.size(); ++i) {
                std::string v;
                tags.get(names[i], v);
                out << ansi.cyan(names[i]) << " " << ansi.arrow() << " v" << v << '\n';
            }
        }
    } else if (cmd == "CLOCK") {
        if (toUpper(a[0]) == "REAL") {
            db.clock().useReal();
            out << ansi.okMark() << " clock = real time\n";
        } else {
            long long when = 0;
            if (!Clock::parse(a[0], when)) {
                fail("malformed time '" + a[0] + "' (use \"YYYY-MM-DD HH:MM\")");
                return true;
            }
            // T-23: versions must stay in time order for the binary search (D-13), so the clock may not be set
            // earlier than the head version's time.
            const VersionInfo& headInfo = db.versions().info(db.versions().head());
            if (db.versions().head() > 0 && when < headInfo.time) {
                fail("clock cannot move backwards (head v" + std::to_string(db.versions().head()) + " is at " +
                     formatTime(headInfo.time) + ")");
                return true;
            }
            db.clock().setFixed(when);
            out << ansi.okMark() << " clock = " << formatTime(when) << '\n';
        }
    } else if (cmd == "TREE") {
        std::string ref = "@head", compareRef;
        int i = 0;
        if (i < argc && toUpper(a[i]) != "--COMPARE") ref = a[i++];
        if (i < argc) {
            if (toUpper(a[i]) != "--COMPARE" || i + 1 >= argc) { fail(std::string("usage: ") + info->usage); return true; }
            compareRef = a[i + 1];
            i += 2;
        }
        if (i != argc) { fail(std::string("usage: ") + info->usage); return true; }
        if (!looksLikeRef(ref, false)) { fail(badRef(ref)); return true; }
        if (!compareRef.empty() && !looksLikeRef(compareRef, false)) { fail(badRef(compareRef)); return true; }
        int v = 0;
        const AVLNode* root = nullptr;
        if (!rootOfRef(ref, v, root)) return true;
        TreePrinter printer(ansi);
        if (compareRef.empty()) {
            printer.print(out, root);
        } else {
            int vc = 0;
            const AVLNode* other = nullptr;
            if (!rootOfRef(compareRef, vc, other)) return true;
            std::size_t newCount = 0, sharedCount = 0;
            printer.printCompare(out, root, other, newCount, sharedCount);
            out << ansi.green("new: " + std::to_string(newCount)) << ansi.dot()
                << ansi.grey("shared with v" + std::to_string(vc) + ": " + std::to_string(sharedCount)) << '\n';
        }
    } else if (cmd == "TRACE" || cmd == "COLOR") {
        const std::string mode = toUpper(a[0]);
        if (mode != "ON" && mode != "OFF") { fail(std::string("usage: ") + info->usage); return true; }
        const bool on = mode == "ON";
        if (cmd == "TRACE") db.setTrace(on ? &traceSink : nullptr);
        else ansi.set(on);
        out << ansi.okMark() << ' ' << (cmd == "TRACE" ? "trace " : "colour ") << (on ? "on" : "off") << '\n';
    } else if (cmd == "EXPORT") {
        const std::string& file = a[argc - 1];
        const bool dot = endsWith(file, ".dot"), html = endsWith(file, ".html");
        if (!dot && !html) { fail("the file name must end in .dot or .html"); return true; }
        if (!looksLikeRef(a[0], false)) { fail(badRef(a[0])); return true; }
        int va = 0, vb = -1;
        const AVLNode* ra = nullptr;
        const AVLNode* rb = nullptr;
        if (!rootOfRef(a[0], va, ra)) return true;
        if (argc == 3) {
            if (!looksLikeRef(a[1], false)) { fail(badRef(a[1])); return true; }
            if (!rootOfRef(a[1], vb, rb)) return true;
        }
        const bool written = dot ? exporter::toDot(file, ra, va, rb, vb) : exporter::toHtml(file, ra, va, rb, vb);
        if (written) out << ansi.okMark() << " wrote " << file << '\n';
        else fail(html ? "cannot write file (an .html picture is limited to 400 nodes; use .dot for bigger trees)"
                       : "cannot write file");
    } else if (cmd == "PLAY") {
        if (!looksLikeRef(a[0], false)) { fail(badRef(a[0])); return true; }
        if (!looksLikeRef(a[1], false)) { fail(badRef(a[1])); return true; }
        long long delayMs = 700;
        if (argc == 3 && !parseNonNegative(a[2], delayMs)) { fail("delay must be a whole number of milliseconds"); return true; }
        int va = 0, vb = 0;
        const AVLNode* ra = nullptr;
        const AVLNode* rb = nullptr;
        if (!rootOfRef(a[0], va, ra) || !rootOfRef(a[1], vb, rb)) return true;
        // Task T-19 (FR-18): redraw the tree for every version from A to B (backwards if A > B), like a time-lapse.
        // Read-only (AC-18): it only reads roots. The screen is cleared between frames only with colour on and a delay.
        (void)ra; (void)rb;
        TreePrinter printer(ansi);
        const int step = va <= vb ? 1 : -1;
        const int frames = (va <= vb ? vb - va : va - vb) + 1;
        int frame = 0;
        for (int v = va;; v += step) {
            ++frame;
            if (ansi.on() && delayMs > 0) out << "\x1b[2J\x1b[H";
            const VersionInfo& vi = db.versions().info(v);
            out << ansi.cyan("frame " + std::to_string(frame) + "/" + std::to_string(frames)) << "  "
                << ansi.bold("v" + std::to_string(v)) << "  " << vi.author << "  \"" << vi.message << "\"\n";
            printer.print(out, db.versions().rootOf(v));
            out << std::flush;
            if (delayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            if (v == vb) break;
        }
    } else if (cmd == "HASHVIZ") {
        hashViz(out, db.table(), ansi);
    } else if (cmd == "STATS") {
        // Task T-21 (FR-14): the memory meter. Path copying vs copy-everything, bars scaled to the larger number.
        const StatsReport r = db.stats();
        const std::size_t biggest = r.copyEverythingNodes > r.nodesAllocated ? r.copyEverythingNodes : r.nodesAllocated;
        const std::string block = ansi.on() ? "█" : "#";
        auto bar = [&](std::size_t value) {
            const std::size_t width = biggest == 0 ? 0 : (value * 30 + biggest - 1) / biggest;
            std::string b;
            for (std::size_t i = 0; i < width; ++i) b += block;
            return b + std::string(30 - width, ' ');
        };
        std::ostringstream ratio, load;
        if (r.nodesAllocated == 0) ratio << "-";
        else ratio << std::fixed << std::setprecision(1)
                   << static_cast<double>(r.copyEverythingNodes) / static_cast<double>(r.nodesAllocated) << "x";
        load << std::fixed << std::setprecision(2) << r.loadFactor;
        out << ansi.cyan("versions " + std::to_string(r.versions)) << ansi.dot() << "live keys " << r.liveKeys << '\n'
            << "path copying     " << ansi.green(bar(r.nodesAllocated)) << ' ' << std::right << std::setw(10)
            << r.nodesAllocated << " nodes\n"
            << "copy-everything  " << ansi.red(bar(r.copyEverythingNodes)) << ' ' << std::setw(10)
            << r.copyEverythingNodes << " nodes  (" << ratio.str() << " the memory of path copying)\n"
            << "hash table " << r.hashSize << " keys" << ansi.dot() << r.buckets << " buckets" << ansi.dot() << "load "
            << load.str() << ansi.dot() << "longest chain " << r.longestChain << '\n';
    } else if (cmd == "VERIFY") {
        const std::string what = argc == 1 ? a[0] : std::string("ALL");
        if (toUpper(what) != "ALL" && !looksLikeRef(what, false)) { fail(badRef(what)); return true; }
        int firstBroken = -1;
        report(db.verify(toUpper(what) == "ALL" ? std::string("ALL") : what, firstBroken));
    } else if (cmd == "TAMPER") {
        if (!looksLikeRef(a[2], true)) { fail(badRef(a[2])); return true; }
        report(db.tamper(a[0], a[1], a[2]));
    } else if (cmd == "RUN") {
        runScript(a[0], out, false);
    } else if (cmd == "DEMO") {
        runScript(argc == 1 ? a[0] : std::string(DEFAULT_STORY), out, true);
    } else if (cmd == "BRANCH") {
        const std::string ref = argc == 2 ? a[1] : std::string("@head");
        if (!looksLikeRef(ref, false)) { fail(badRef(ref)); return true; }
        report(db.branch(a[0], ref));
    } else if (cmd == "CHECKOUT") {
        report(db.checkout(a[0]));
    } else if (cmd == "BRANCHES") {
        // TODO(Shivam, T-32, stretch): needs a facade accessor for the branch table (add it to TRD §5.11 first).
        fail("BRANCHES not implemented yet (T-32, stretch)");
    } else if (cmd == "HELP") {
        if (argc == 1) {
            const CommandInfo* c = findCommand(toUpper(a[0]));
            if (c == nullptr) { fail("no command '" + a[0] + "'. Type HELP."); return true; }
            out << ansi.cyan(c->usage) << '\n' << "  " << c->help << '\n' << "  example: " << c->example << '\n';
        } else {
            out << ansi.cyan("Commands") << " (names are case-insensitive; keys and values are case-sensitive)\n"
                << "References: vN, @vN, @tag, @\"YYYY-MM-DD HH:MM\", @head. Quote values with spaces.\n";
            for (const CommandInfo& c : COMMANDS) out << "  " << std::left << std::setw(40) << c.usage << c.help << '\n';
            out << "HELP <command> shows an example.\n";
        }
    } else if (cmd == "EXIT") {
        return false;
    }
    return true;
}
