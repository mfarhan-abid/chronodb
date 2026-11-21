#include "chronodb/ConsoleApp.h"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>

#include "chronodb/Ansi.h"
#include "chronodb/CommandParser.h"
#include "chronodb/Exporter.h"
#include "chronodb/HashViz.h"
#include "chronodb/Suggest.h"
#include "chronodb/TreePrinter.h"

// CON-03: the menu console. Every action goes through the ChronoDB facade (or the read-only helpers TreePrinter,
// HashViz, Exporter, suggest::editDistance). CommandParser is used only for expert mode, import (RUN-style) and the
// step-by-step TRACE of one insert. Lists use our DynamicArray.

namespace console {

namespace {

std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return r;
}

std::string hhmm(long long t) {
    if (t == 0) return "--:--";
    const std::string s = Clock::format(t);
    return s.size() >= 16 ? s.substr(11, 5) : s;
}

std::string today() {
    const std::string s = Clock::format(static_cast<long long>(std::time(nullptr)));
    return s.substr(0, 10);
}

bool hasSpace(const std::string& s) {
    return s.find(' ') != std::string::npos || s.find('\t') != std::string::npos;
}

bool allDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}

MenuItem item(const char* key, const char* label, const char* hint) {
    return MenuItem{key, label, hint, true, ""};
}

// Counts the nodes of newRoot that are new compared with oldRoot (what TREE --compare shows).
void copiedCounts(const AVLNode* oldRoot, const AVLNode* newRoot, std::size_t& fresh, std::size_t& shared) {
    Ansi plain(false);
    TreePrinter printer(plain);
    std::ostringstream ignored;
    printer.printCompare(ignored, newRoot, oldRoot, fresh, shared);
}

// Number of probes the "latest version at or before t" binary search makes (VersionTable::atOrBefore's rule).
int searchSteps(const VersionTable& vt, long long t) {
    int lo = 1, hi = vt.head(), steps = 0;
    while (lo <= hi) {
        const int mid = lo + (hi - lo) / 2;
        ++steps;
        if (vt.info(mid).time <= t) lo = mid + 1;
        else hi = mid - 1;
    }
    return steps;
}

}  // namespace

ConsoleApp::ConsoleApp(ChronoDB& database, std::istream& in, std::ostream& out, bool plain)
    : db(database), ui(in, out, plain) {
    ui.setHelp(helpThunk, this);
}

void ConsoleApp::helpThunk(void* self) {
    static_cast<ConsoleApp*>(self)->help();
}

std::string ConsoleApp::sep() const {
    return ui.plain() ? "  -  " : "  \xC2\xB7  ";
}

std::string ConsoleApp::status() const {
    const StatsReport s = db.stats();
    std::string st = "CHRONODB" + sep() + "head v" + std::to_string(db.versions().head()) + sep() +
                     std::to_string(s.liveKeys) + (s.liveKeys == 1 ? " key" : " keys") + sep() + "author: " + author;
    if (inGroup) st += sep() + "[transaction: " + std::to_string(db.stagedCount()) + " staged]";
    return st;
}

void ConsoleApp::showHeader(const std::string& where) {
    ui.header(where, status());
}

// ---------------------------------------------------------------- startup and main menu

void ConsoleApp::loadSample() {
    const char* const keys[] = {"25k-0801:DS", "25k-0580:DS", "25k-0799:DS", "25k-0612:DS",
                                "25k-0455:DS", "25k-0733:DS", "25k-0901:DS", "99k-0000:DS"};
    const char* const marks[] = {"78", "91", "66", "84", "59", "72", "88", "50"};
    for (int i = 0; i < 8; ++i) db.set(keys[i], marks[i]);
    ui.ok("Loaded 8 sample marks: versions v1 to v" + std::to_string(db.versions().head()) + ", one per change.");
}

void ConsoleApp::startup() {
    ui.clear();
    ui.box("CHRONODB" + sep() + "a database that never forgets");
    ui.line("Every change you make is saved as a new version, so nothing is ever lost.");
    db.setAuthor(author);                                   // the sample data is saved under the default author
    if (db.versions().head() == 0) {
        if (ui.askYesNo("The database is empty. Load the sample class to try it out?", true)) loadSample();
    } else {
        ui.line("The database already has " + std::to_string(db.versions().head()) + " versions.");
    }
    if (ui.ended()) return;
    std::string name;
    if (ui.ask("Who are you? (name saved with every change)", "", author, name)) {
        if (hasSpace(name)) ui.warn("Names cannot contain spaces; using " + author + ".");
        else author = name;
    }
    db.setAuthor(author);
}

int ConsoleApp::run() {
    startup();
    while (!ui.ended()) {
        showHeader("CHRONODB" + sep() + "main menu");
        DynamicArray<MenuItem> m;
        m.push_back(item("1", "View all data", "see every key and value right now"));
        m.push_back(item("2", "Add or change a value", "guided: pick or type a key, then a value"));
        m.push_back(item("3", "Delete a key", "choose from a list, confirm"));
        m.push_back(item("4", "Search", "find keys by the start of their name"));
        m.push_back(item("5", "Time travel", "see the data as it was at a version or a clock time"));
        m.push_back(item("6", "Compare two versions", "what was added, changed or removed"));
        m.push_back(item("7", "History of a key", "every value it had, and who changed it last"));
        m.push_back(item("8", "Undo, redo or restore", "go back safely (history is never erased)"));
        m.push_back(item("9", "Group changes", "make several changes count as one version"));
        m.push_back(item("10", "Under the hood", "tree, hash table, memory saved"));
        m.push_back(item("11", "Check history is safe", "verify that no old version was tampered with"));
        m.push_back(item("12", "Admin tools", "author, tags, import, export, expert mode"));
        m.push_back(item("H", "Help", "how ChronoDB works and how to add data"));
        m.push_back(item("0", "Exit", ""));
        const int c = ui.menu("Main menu", m);
        if (c < 0) continue;                       // Enter: show the menu again (end of input leaves the loop)
        const std::string key = m[static_cast<std::size_t>(c)].key;
        if (key == "0") break;
        if (key == "1") viewAll();
        else if (key == "2") addOrChange("");
        else if (key == "3") deleteKey("");
        else if (key == "4") search();
        else if (key == "5") timeTravel();
        else if (key == "6") compare();
        else if (key == "7") history("");
        else if (key == "8") undoRedo();
        else if (key == "9") group();
        else if (key == "10") underTheHood();
        else if (key == "11") verify();
        else if (key == "12") admin();
        else if (key == "H") help();
        ui.pressEnter();
    }
    ui.line("Goodbye. (ChronoDB keeps its data in memory: it is not saved to disk.)");
    return 0;
}

// ---------------------------------------------------------------- shared pickers

bool ConsoleApp::pickKey(const std::string& title, bool allowNew, std::string& key) {
    DynamicArray<KeyValue> rows;
    db.keys("", rows);
    DynamicArray<std::string> names;
    for (std::size_t i = 0; i < rows.size(); ++i) names.push_back(rows[i].key);
    std::string typed;
    const int i = ui.pickFromList(title, names, allowNew, typed);
    if (i == -1) return false;
    key = i >= 0 ? names[static_cast<std::size_t>(i)] : typed;
    if (hasSpace(key)) {
        ui.err("Keys cannot contain spaces (they would break the command line). Try 25k-0123:DS.");
        return false;
    }
    return true;
}

void ConsoleApp::showVersions(int count) {
    const VersionTable& vt = db.versions();
    for (int v = vt.head(); v >= 0 && v > vt.head() - count; --v) {
        const VersionInfo& i = vt.info(v);
        ui.line("  " + ui.bold("v" + std::to_string(v)) + "  " + i.author + "  " + hhmm(i.time) + "  \"" + ui.shorten(i.message, 40) + "\"");
    }
    if (vt.head() >= count) ui.line(ui.dim("  ... older versions: type their number"));
}

bool ConsoleApp::pickVersion(const std::string& prompt, int def, int& version) {
    while (true) {
        std::string a;
        if (!ui.ask(prompt, "v3", "v" + std::to_string(def), a)) return false;
        std::string digits = (a[0] == 'v' || a[0] == 'V') ? a.substr(1) : a;
        if (!allDigits(digits) || digits.size() > 9) { ui.err("Type a version like v3 (or just 3)."); continue; }
        const int v = std::stoi(digits);
        if (!db.versions().exists(v)) {
            ui.err("There is no v" + std::to_string(v) + ": versions go from v0 to v" + std::to_string(db.versions().head()) + ".");
            continue;
        }
        version = v;
        return true;
    }
}

void ConsoleApp::tableAt(int version) {
    DynamicArray<KeyValue> rows;
    db.range("", "\x7f", "v" + std::to_string(version), rows);
    DynamicArray<std::string> cols;
    cols.push_back("KEY");
    cols.push_back("VALUE");
    DynamicArray<DynamicArray<std::string>> cells;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        DynamicArray<std::string> r;
        r.push_back(rows[i].key);
        r.push_back(rows[i].value);
        cells.push_back(r);
    }
    ui.table(cols, cells);
}

// Result line after a SET/DEL that created a version: what was copied and what is shared.
void ConsoleApp::afterChange(int before, const std::string& what) {
    const int head = db.versions().head();
    std::size_t fresh = 0, shared = 0;
    copiedCounts(db.versions().rootOf(before), db.versions().rootOf(head), fresh, shared);
    ui.ok(what + " as v" + std::to_string(head) + ". Only the path to this key was copied (" + std::to_string(fresh) +
          (fresh == 1 ? " node" : " nodes") + "); everything else (" + std::to_string(shared) + ") is shared with v" +
          std::to_string(before) + ".");
    ui.tip("path copying: a change copies about log n nodes, so every old version stays readable for almost no memory.");
}

// ---------------------------------------------------------------- 1 View all data

void ConsoleApp::viewAll() {
    showHeader("View all data");
    DynamicArray<KeyValue> rows;
    db.keys("", rows);
    if (rows.empty()) {
        ui.warn("The database is empty. Use 2 (Add or change a value) to add your first mark.");
        return;
    }
    DynamicArray<std::string> cols;
    cols.push_back("KEY");
    cols.push_back("VALUE");
    cols.push_back("LAST CHANGED");
    DynamicArray<DynamicArray<std::string>> cells;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        ChangeEvent ev{0, "", false, ""};
        VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
        DynamicArray<std::string> r;
        r.push_back(rows[i].key);
        r.push_back(rows[i].value);
        r.push_back(db.blame(rows[i].key, ev, info).ok
                        ? "v" + std::to_string(ev.version) + " by " + info.author + ", " + hhmm(info.time) : "");
        cells.push_back(r);
    }
    ui.table(cols, cells);
    ui.line(std::to_string(rows.size()) + (rows.size() == 1 ? " key" : " keys") + " at head v" + std::to_string(db.versions().head()) + ", sorted by name.");
    ui.tip("the values come from the hash table (O(1) per key); the order comes from walking the AVL tree in order.");
}

// ---------------------------------------------------------------- 2 Add or change

void ConsoleApp::addOrChange(const std::string& presetKey) {
    bool again = true;
    while (again && !ui.ended()) {
        showHeader(inGroup ? "Group changes  >  add or change" : "Add or change a value");
        std::string key = presetKey, value;
        bool mark = false;
        if (key.empty()) {
            DynamicArray<MenuItem> kinds;
            kinds.push_back(item("1", "Student mark", "roll number + subject + mark 0-100, e.g. 25k-0799:DS"));
            kinds.push_back(item("2", "Any key and value", "free text"));
            const int k = ui.menu("What kind of data?", kinds);
            if (k < 0) return;
            mark = k == 0;
            if (!pickKey(mark ? "Pick a mark to change, or type a new roll number (e.g. 25k-0123)" : "Pick a key, or type a new one",
                         true, key)) return;
            if (mark && key.find(':') == std::string::npos) {
                DynamicArray<std::string> subjects;
                subjects.push_back("DS");
                subjects.push_back("OOP");
                subjects.push_back("COAL");
                subjects.push_back("DISC");
                std::string typed;
                const int s = ui.pickFromList("Subject for " + key, subjects, true, typed);
                if (s == -1) return;
                const std::string subject = s >= 0 ? subjects[static_cast<std::size_t>(s)] : typed;
                if (hasSpace(subject)) { ui.err("Subjects cannot contain spaces."); return; }
                key += ":" + subject;
            }
        } else {
            mark = key.find(':') != std::string::npos;
        }
        std::string current;
        const bool exists = db.get(key, current);
        if (exists) ui.line("Current value of " + ui.bold(key) + ": " + current);
        if (mark) {
            int m = 0;
            const int def = exists && allDigits(current) && current.size() < 4 ? std::stoi(current) : -1;
            if (!ui.askNumber("Mark", 0, 100, def, m)) return;
            value = std::to_string(m);
        } else if (!ui.ask("Value", "any text", exists ? current : "", value)) {
            return;
        }
        const std::string question = exists ? "Change " + key + " from " + current + " to " + value + "?" : "Add " + key + " = " + value + "?";
        if (!ui.askYesNo(question, true)) {
            ui.warn("Nothing changed.");
            return;
        }
        const int before = db.versions().head();
        const Status st = db.set(key, value);
        if (!st.ok) { ui.err(st.message); return; }
        if (inGroup) {
            staged.push_back((exists ? "change " : "add ") + key + " = " + value);
            ui.ok("Staged (" + std::to_string(db.stagedCount()) + " waiting). It is saved when you save the group.");
        } else {
            afterChange(before, "Saved");
        }
        again = presetKey.empty() && ui.askYesNo("Add another?", false);
    }
}

// ---------------------------------------------------------------- 3 Delete

void ConsoleApp::deleteKey(const std::string& presetKey) {
    showHeader(inGroup ? "Group changes  >  delete" : "Delete a key");
    std::string key = presetKey;
    if (key.empty()) {
        DynamicArray<KeyValue> rows;
        db.keys("", rows);
        if (rows.empty()) { ui.warn("There is nothing to delete yet."); return; }
        if (!pickKey("Which key do you want to delete?", false, key)) return;
    }
    std::string current;
    if (!db.get(key, current)) {
        ui.warn("There is no key " + key + " right now, so nothing was deleted (no version created).");
        return;
    }
    if (!ui.askYesNo("Delete " + key + " (value " + current + ")?", false)) {
        ui.warn("Nothing deleted.");
        return;
    }
    const int before = db.versions().head();
    const Status st = db.del(key);
    if (!st.ok) { ui.err(st.message); return; }
    if (inGroup) {
        staged.push_back("delete " + key);
        ui.ok("Staged (" + std::to_string(db.stagedCount()) + " waiting).");
        return;
    }
    ui.ok("Deleted in v" + std::to_string(db.versions().head()) + ". Older versions still have it (v" + std::to_string(before) + " still shows " + current + ").");
    ui.tip("a delete writes a tombstone on a copied path; the old nodes are untouched.");
}

// ---------------------------------------------------------------- 4 Search

void ConsoleApp::search() {
    showHeader("Search");
    std::string prefix;
    if (!ui.ask("Type the start of a key name", "25k-07", "", prefix)) return;
    DynamicArray<KeyValue> found;
    db.keys(prefix, found);
    if (found.empty()) {
        DynamicArray<KeyValue> all;
        db.keys("", all);
        std::size_t best = 1000;
        std::string guess;
        for (std::size_t i = 0; i < all.size(); ++i) {
            const std::size_t d = suggest::editDistance(prefix, all[i].key.substr(0, prefix.size()));
            if (d < best) { best = d; guess = all[i].key; }
        }
        if (guess.empty() || best > 2) { ui.warn("No key starts with " + prefix + "."); return; }
        ui.warn("No key starts with " + prefix + ". Did you mean " + guess + "?");
        if (!ui.askYesNo("Use " + guess + "?", true)) return;
        db.keys(guess, found);
    }
    DynamicArray<std::string> names;
    for (std::size_t i = 0; i < found.size(); ++i) names.push_back(found[i].key + "  =  " + found[i].value);
    ui.line(std::to_string(found.size()) + (found.size() == 1 ? " match:" : " matches:"));
    std::string typed;
    const int i = ui.pickFromList("Pick one to work with", names, false, typed);
    if (i < 0) return;
    const std::string key = found[static_cast<std::size_t>(i)].key;
    DynamicArray<MenuItem> acts;
    acts.push_back(item("1", "View history", "every value it had"));
    acts.push_back(item("2", "Change value", ""));
    acts.push_back(item("3", "Delete", ""));
    const int a = ui.menu("What do you want to do with " + key + "?", acts);
    if (a == 0) history(key);
    else if (a == 1) addOrChange(key);
    else if (a == 2) deleteKey(key);
    ui.tip("KEYS prefix search walks only the part of the AVL tree where those keys can be: O(log n + matches).");
}

// ---------------------------------------------------------------- 5 Time travel

void ConsoleApp::timeTravel() {
    showHeader("Time travel");
    if (db.versions().head() == 0) { ui.warn("There are no versions yet: add some data first."); return; }
    DynamicArray<MenuItem> m;
    m.push_back(item("1", "By version", "pick a version from the list"));
    m.push_back(item("2", "By clock time", "the data as it was at a time, e.g. 18:00"));
    const int c = ui.menu("How do you want to travel?", m);
    if (c < 0) return;
    int v = 0;
    if (c == 0) {
        showVersions(10);
        if (!pickVersion("Which version?", db.versions().head(), v)) return;
    } else {
        std::string when;
        if (!ui.ask("Time (HH:MM today, or YYYY-MM-DD HH:MM)", "18:00", "", when)) return;
        if (when.size() == 5) when = today() + " " + when;
        long long t = 0;
        if (!Clock::parse(when, t)) { ui.err("\"" + when + "\" is not a time I understand. Use 18:00 or 2026-11-20 18:00."); return; }
        const Status st = db.resolve("@\"" + when + "\"", v);
        if (!st.ok) { ui.err(st.message); return; }
        const int steps = searchSteps(db.versions(), t);
        ui.ok("At " + when + " the current version was v" + std::to_string(v) + " (found by binary search in " +
              std::to_string(steps) + (steps == 1 ? " step" : " steps") + ").");
        ui.tip("version times only grow, so finding \"the latest version at or before t\" is a binary search: O(log V).");
    }
    const VersionInfo& info = db.versions().info(v);
    ui.line("Data at " + ui.bold("v" + std::to_string(v)) + " (" + info.author + ", " + hhmm(info.time) + ", \"" + info.message + "\"):");
    tableAt(v);
    if (v != db.versions().head() && ui.askYesNo("Restore this version (it becomes a new version; nothing is erased)?", false)) {
        const Status st = db.rollback("v" + std::to_string(v));
        if (st.ok) ui.ok("Restored: " + st.message + ". Now at v" + std::to_string(db.versions().head()) + ".");
        else ui.err(st.message);
    }
}

// ---------------------------------------------------------------- 6 Compare

void ConsoleApp::compare() {
    showHeader("Compare two versions");
    const int head = db.versions().head();
    if (head == 0) { ui.warn("There is only v0 (empty). Add some data first."); return; }
    showVersions(10);
    int a = 0, b = 0;
    if (!pickVersion("From version", head - 1, a) || !pickVersion("To version", head, b)) return;
    DynamicArray<Change> changes;
    DiffStats st{0, 0, 0, 0, 0};
    db.diff("v" + std::to_string(a), "v" + std::to_string(b), changes, st);
    const std::string arrow = ui.plain() ? " -> " : " \xE2\x86\x92 ";
    if (changes.empty()) ui.ok("No differences between v" + std::to_string(a) + " and v" + std::to_string(b) + ".");
    for (std::size_t i = 0; i < changes.size(); ++i) {
        const Change& c = changes[i];
        if (c.kind == Change::ADDED) ui.line("  added    " + c.key + " = " + c.newValue);
        else if (c.kind == Change::REMOVED) ui.line("  removed  " + c.key + " (was " + c.oldValue + ")");
        else ui.line("  changed  " + c.key + ": " + c.oldValue + arrow + c.newValue);
    }
    ui.line("Looked at " + std::to_string(st.visited) + " of " + std::to_string(st.totalA + st.totalB) + " nodes; skipped " +
            std::to_string(st.skippedByPointer) + (st.skippedByPointer == 1 ? " part" : " parts") + " that both versions share.");
    ui.tip("DIFF skips any subtree the two versions share (same pointer); far-apart versions can still cost O(n).");
}

// ---------------------------------------------------------------- 7 History

void ConsoleApp::history(const std::string& presetKey) {
    showHeader("History of a key");
    std::string key = presetKey;
    if (key.empty() && !pickKey("Which key? (deleted keys: type the name)", true, key)) return;
    DynamicArray<ChangeEvent> events;
    db.history(key, events);
    if (events.empty()) { ui.warn(key + " has never been changed."); return; }
    const std::string arrow = ui.plain() ? "-> " : "\xE2\x86\x92 ";
    ui.line("Timeline of " + ui.bold(key) + ":");
    for (std::size_t i = 0; i < events.size(); ++i) {
        const ChangeEvent& e = events[i];
        const VersionInfo& info = db.versions().info(e.version);
        std::string text = "  " + std::string(i == 0 ? "   " : arrow) + "v" + std::to_string(e.version) + sep() +
                           (e.deleted ? "(deleted)" : e.value) + sep() + info.author + sep() + hhmm(info.time);
        if (e.cause != "SET" && e.cause != "DEL") text += "  [" + lower(e.cause) + "]";
        if (!info.message.empty() && e.cause != "SET" && e.cause != "DEL") text += "  \"" + info.message + "\"";
        ui.line(text);
    }
    ChangeEvent ev{0, "", false, ""};
    VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
    if (db.blame(key, ev, info).ok) {
        ui.ok("Last changed by " + info.author + " in v" + std::to_string(ev.version) + " at " + hhmm(info.time) + ": " + info.message);
    }
    ui.tip("each key keeps its own list of changes, so HISTORY is O(changes) and BLAME is O(1).");
}

// ---------------------------------------------------------------- 8 Undo / redo / restore

void ConsoleApp::undoRedo() {
    showHeader("Undo, redo or restore");
    const int head = db.versions().head();
    const VersionInfo& last = db.versions().info(head);
    DynamicArray<MenuItem> m;
    MenuItem undo = item("1", "Undo", "");
    undo.hint = "go back to before v" + std::to_string(head) + " (" + last.author + ": \"" + last.message + "\")";
    if (!db.canUndo()) { undo.enabled = false; undo.reason = "nothing to undo yet"; }
    MenuItem redo = item("2", "Redo", "re-apply the change you just undid");
    if (!db.canRedo()) { redo.enabled = false; redo.reason = "nothing to redo: there is no undone change"; }
    m.push_back(undo);
    m.push_back(redo);
    m.push_back(item("3", "Restore an old version", "pick any version; it becomes the new head"));
    const int c = ui.menu("What do you want to do?", m);
    if (c < 0) return;
    Status st{false, ""};
    if (c == 0) {
        if (!ui.askYesNo("Undo the last change?", true)) return;
        st = db.undo();
    } else if (c == 1) {
        if (!ui.askYesNo("Redo it?", true)) return;
        st = db.redo();
    } else {
        showVersions(10);
        int v = 0;
        if (!pickVersion("Restore which version?", head > 0 ? head - 1 : 0, v)) return;
        if (!ui.askYesNo("Restore v" + std::to_string(v) + "? (a new version is created; nothing is erased)", true)) return;
        st = db.rollback("v" + std::to_string(v));
    }
    if (!st.ok) { ui.err(st.message); return; }
    ui.ok(st.message + ". Now at v" + std::to_string(db.versions().head()) + ".");
    ui.tip("a version is just a pointer to a tree root, so undo / redo / restore are O(1): 0 new nodes.");
}

// ---------------------------------------------------------------- 9 Group changes

void ConsoleApp::group() {
    if (!inGroup) {
        const Status st = db.begin();
        if (!st.ok) { ui.err(st.message); return; }
        inGroup = true;
        staged.clear();
    }
    while (!ui.ended()) {
        showHeader("Group changes");
        ui.line("Changes you make here are staged. They become ONE version when you save the group.");
        DynamicArray<MenuItem> m;
        m.push_back(item("1", "Add or change a value", ""));
        m.push_back(item("2", "Delete a key", ""));
        m.push_back(item("3", "Show staged changes", ""));
        MenuItem save = item("4", "Save all as ONE version", "");
        MenuItem cancel = item("5", "Cancel all", "nothing is changed");
        if (db.stagedCount() == 0) { save.enabled = false; save.reason = "nothing staged yet"; }
        m.push_back(save);
        m.push_back(cancel);
        const int c = ui.menu("Group menu", m);
        if (c == 0) addOrChange("");
        else if (c == 1) deleteKey("");
        else if (c == 2) {
            if (staged.empty()) ui.line("  (nothing staged yet)");
            for (std::size_t i = 0; i < staged.size(); ++i) ui.line("  " + std::to_string(i + 1) + ". " + staged[i]);
        } else if (c == 3 || c == 4 || c < 0) {
            bool doSave = c == 3;
            if (c < 0) {                                       // leaving: never leave a transaction half open
                doSave = db.stagedCount() > 0 && !ui.ended() &&
                         ui.askYesNo("Save the " + std::to_string(db.stagedCount()) + " staged changes as one version?", true);
            }
            if (doSave) {
                std::string msg;
                const std::string def = "group of " + std::to_string(db.stagedCount()) + " changes";
                if (!ui.ask("Message for this version", "re-checked marks", def, msg)) msg = def;
                const Status st = db.commit(msg);
                if (st.ok) ui.ok(st.message + ".");
                else ui.err(st.message);
                if (st.ok) ui.tip("a transaction applies all staged changes to one new root: one version, all or nothing.");
            } else {
                db.abort();
                ui.ok("Cancelled: nothing was changed.");
            }
            inGroup = false;
            staged.clear();
            return;
        }
        ui.pressEnter();
    }
    if (inGroup) {                                          // input ended inside the wizard
        db.abort();
        inGroup = false;
    }
}

// ---------------------------------------------------------------- 10 Under the hood

void ConsoleApp::underTheHood() {
    showHeader("Under the hood");
    DynamicArray<MenuItem> m;
    m.push_back(item("1", "Draw the tree", "the AVL tree of the current version"));
    m.push_back(item("2", "What did the last change copy?", "new nodes vs nodes shared with the version before"));
    m.push_back(item("3", "Watch an insert step by step", "every comparison, copy and rotation (saves the value)"));
    m.push_back(item("4", "Hash table", "buckets and chains behind the fast lookups"));
    m.push_back(item("5", "Memory saved", "path copying vs copying everything"));
    const int c = ui.menu("What do you want to see?", m);
    Ansi plain(false);
    const int head = db.versions().head();
    if (c == 0) {
        TreePrinter(plain).print(ui.out(), db.versions().rootOf(head));
        ui.tip("each line is a node: (h = height, bf = balance factor); AVL keeps every bf in -1..1.");
    } else if (c == 1) {
        if (head == 0) { ui.warn("No change has been made yet."); return; }
        std::size_t fresh = 0, shared = 0;
        TreePrinter(plain).printCompare(ui.out(), db.versions().rootOf(head), db.versions().rootOf(head - 1), fresh, shared);
        ui.ok("v" + std::to_string(head) + " has " + std::to_string(fresh) + " new nodes (marked NEW) and shares " +
              std::to_string(shared) + " with v" + std::to_string(head - 1) + ".");
        ui.tip("0 new nodes means the last change was an undo, redo or restore: only a pointer moved.");
    } else if (c == 2) {
        std::string key, value;
        if (!ui.ask("Key to insert", "25k-0123:DS", "", key)) return;
        if (hasSpace(key)) { ui.err("Keys cannot contain spaces."); return; }
        if (!ui.ask("Value", "75", "", value)) return;
        if (!ui.askYesNo("This really saves the value as a new version. Continue?", true)) return;
        CommandParser parser(db, plain);
        std::ostringstream ignored, trace;
        std::string quoted;
        for (char ch : value) { if (ch == '"' || ch == '\\') quoted += '\\'; quoted += ch; }
        parser.execute("TRACE ON", ignored);
        parser.execute("SET " + key + " \"" + quoted + "\"", trace);
        parser.execute("TRACE OFF", ignored);
        ui.out() << trace.str();
        ui.tip("only the nodes on the path from the root to the key were copied; a rotation builds new nodes too.");
    } else if (c == 3) {
        hashViz(ui.out(), db.table(), plain);
        ui.tip("separate chaining with FNV-1a; the table doubles when it is 75% full, so a lookup stays O(1) on average.");
    } else if (c == 4) {
        const StatsReport s = db.stats();
        ui.line("Versions: " + std::to_string(s.versions) + sep() + "live keys: " + std::to_string(s.liveKeys));
        ui.line("Path copying (ChronoDB):  " + std::to_string(s.nodesAllocated) + " nodes for all versions");
        ui.line("Copying everything:       " + std::to_string(s.copyEverythingNodes) + " nodes");
        if (s.nodesAllocated > 0) {
            char ratio[32];
            std::snprintf(ratio, sizeof ratio, "%.1f", static_cast<double>(s.copyEverythingNodes) / static_cast<double>(s.nodesAllocated));
            ui.ok("Copying everything would need " + std::string(ratio) + "x more nodes. The gap grows with size (about 2,289x at 100,000 changes).");
        }
        ui.tip("a naive store copies all n keys per change; ChronoDB copies about log n.");
    }
}

// ---------------------------------------------------------------- 11 Verify

void ConsoleApp::verify() {
    showHeader("Check history is safe");
    int first = -1;
    const Status st = db.verify("all", first);
    if (st.ok) ui.ok("All " + std::to_string(db.versions().head() + 1) + " versions are intact.");
    else ui.err("Version v" + std::to_string(first) + " was changed after it was sealed.");
    ui.tip("each version's seal hashes the seal before it, so changing any old version breaks the chain from there on.");
}

// ---------------------------------------------------------------- 12 Admin

void ConsoleApp::admin() {
    showHeader("Admin tools");
    DynamicArray<MenuItem> m;
    m.push_back(item("1", "Switch author", "who is making the changes"));
    m.push_back(item("2", "Name a version (tags)", "e.g. marks-entered; also lists the tags"));
    m.push_back(item("3", "Import commands from a file", "runs a text file of commands"));
    m.push_back(item("4", "Export a tree picture (HTML)", "two versions sharing memory, for a browser"));
    m.push_back(item("5", "Expert command line", "the old command mode (BACK returns)"));
    m.push_back(item("6", ui.plain() ? "Plain text mode: ON" : "Plain text mode: OFF", "no colours or styles"));
    const int c = ui.menu("Admin", m);
    if (c == 0) {
        std::string name;
        if (!ui.ask("New author name", "prof_khan", author, name)) return;
        if (hasSpace(name)) { ui.err("Names cannot contain spaces."); return; }
        author = name;
        db.setAuthor(author);
        ui.ok("Changes are now saved as " + author + ".");
    } else if (c == 1) {
        tags();
    } else if (c == 2) {
        importFile();
    } else if (c == 3) {
        exportHtml();
    } else if (c == 4) {
        expert();
    } else if (c == 5) {
        ui.setPlain(!ui.plain());
        ui.ok(std::string("Plain text mode is now ") + (ui.plain() ? "on." : "off."));
    }
}

void ConsoleApp::tags() {
    const HashTable& t = db.tags();
    ui.line(ui.bold("Tags now:"));
    if (t.size() == 0) ui.line("  (no tags yet)");
    for (std::size_t b = 0; b < t.bucketCount(); ++b) {
        DynamicArray<std::string> names;
        t.bucketKeys(b, names);
        for (std::size_t i = 0; i < names.size(); ++i) {
            std::string v;
            t.get(names[i], v);
            ui.line("  " + names[i] + "  ->  v" + v);
        }
    }
    if (!ui.askYesNo("Name a version now?", true)) return;
    showVersions(10);
    int v = 0;
    if (!pickVersion("Which version?", db.versions().head(), v)) return;
    std::string name;
    if (!ui.ask("Tag name", "marks-entered", "", name)) return;
    Status st = db.tag("v" + std::to_string(v), name, false);
    if (!st.ok && st.message.find("tag exists") != std::string::npos && ui.askYesNo("That name is already used. Move it to v" + std::to_string(v) + "?", false)) {
        st = db.tag("v" + std::to_string(v), name, true);
    }
    if (st.ok) {
        ui.ok("v" + std::to_string(v) + " is now called " + name + ". Use @" + name + " in Time travel or the expert mode.");
        ui.tip("tags live in a second hash table: name -> version, O(1).");
    } else {
        ui.err(st.message);
    }
}

void ConsoleApp::importFile() {
    std::string path;
    if (!ui.ask("File with one command per line", "demo/quick.txt", "", path)) return;
    std::ifstream in(path);
    if (!in) { ui.err("Cannot open " + path + ". Paths are relative to the folder you started ChronoDB in."); return; }
    Ansi plain(false);
    CommandParser parser(db, plain);
    std::string line;
    int lineNo = 0, okCount = 0, errCount = 0;
    DynamicArray<std::string> problems;
    const int before = db.versions().head();
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#') continue;
        std::ostringstream out;
        const bool keepGoing = parser.execute(line, out);
        const std::string text = out.str();
        if (text.rfind("ERR", 0) == 0) {
            ++errCount;
            problems.push_back("line " + std::to_string(lineNo) + ": " + text.substr(4, text.find('\n') == std::string::npos ? std::string::npos : text.find('\n') - 4));
        } else {
            ++okCount;
        }
        if (!keepGoing) break;
    }
    db.setAuthor(author);                                  // the file may have switched authors
    ui.ok(std::to_string(okCount) + " commands ok, " + std::to_string(errCount) + (errCount == 1 ? " error" : " errors") +
          ". Head moved from v" + std::to_string(before) + " to v" + std::to_string(db.versions().head()) + ".");
    for (std::size_t i = 0; i < problems.size() && i < 15; ++i) ui.line("  " + problems[i]);
}

void ConsoleApp::exportHtml() {
    const int head = db.versions().head();
    if (head == 0) { ui.warn("There is nothing to draw yet."); return; }
    showVersions(10);
    int a = 0, b = 0;
    if (!pickVersion("First version", head - 1, a) || !pickVersion("Second version", head, b)) return;
    std::string name;
    if (!ui.ask("File name", "sharing", "sharing", name)) return;
    if (hasSpace(name) || name.find('/') != std::string::npos) { ui.err("Use a simple name without spaces or slashes."); return; }
    const std::string path = "exports/" + name + ".html";
    if (exporter::toHtml(path, db.versions().rootOf(a), a, db.versions().rootOf(b), b)) {
        ui.ok("Wrote " + path + ". Open it in a browser (macOS: open " + path + ").");
        ui.tip("shared nodes are drawn once: the picture shows two versions sharing one tree.");
    } else {
        ui.err("Could not write " + path + " (the exports folder must exist, and an HTML picture holds at most 400 nodes).");
    }
}

void ConsoleApp::expert() {
    ui.line("Expert command line. Type HELP for the commands, BACK to return to the menu.");
    Ansi ansi(!ui.plain());
    CommandParser parser(db, ansi);
    while (!ui.ended()) {
        ui.out() << parser.prompt() << std::flush;
        std::string line;
        if (!ui.readLine(line)) break;
        if (lower(line) == "back") break;
        if (!parser.execute(line, ui.out())) break;
    }
    db.setAuthor(author);
}

// ---------------------------------------------------------------- Help

void ConsoleApp::help() {
    showHeader("Help");
    ui.line(ui.bold("1. What is ChronoDB?"));
    ui.line("  A small database of keys and values (for example 25k-0799:DS = 66).");
    ui.line("  It never overwrites anything: every change is saved as a new version (v1, v2, ...).");
    ui.line("  You can look at any old version, compare versions, see who changed a value,");
    ui.line("  and undo safely. History is never erased, and it is sealed so tampering is caught.");
    ui.line("  Inside it is a persistent AVL tree: a change copies only a few nodes, the rest is shared.");
    ui.pressEnter();
    ui.line("");
    ui.line(ui.bold("2. How to add data"));
    ui.line("  1) In the main menu type 2 (Add or change a value) and press Enter.");
    ui.line("  2) Type 1 for a student mark.");
    ui.line("  3) Type a new roll number, e.g. 25k-0123 (or pick an existing mark by its number).");
    ui.line("  4) Pick the subject, e.g. 1 for DS.");
    ui.line("  5) Type the mark, e.g. 76, and answer y to confirm.");
    ui.line("  You see:  Saved as v9. Only the path to this key was copied (4 nodes); ...");
    ui.pressEnter();
    ui.line("");
    ui.line(ui.bold("3. What each menu item does"));
    ui.line("   1 View all data         every key and value now, with who changed it last");
    ui.line("   2 Add or change         guided: key, then value; one new version");
    ui.line("   3 Delete a key          old versions keep it");
    ui.line("   4 Search                keys starting with what you type (with did-you-mean)");
    ui.line("   5 Time travel           data at a version or at a clock time; restore it");
    ui.line("   6 Compare               added / changed / removed between two versions");
    ui.line("   7 History of a key      every value and who changed it");
    ui.line("   8 Undo / redo / restore go back safely; nothing is erased");
    ui.line("   9 Group changes         several changes saved as ONE version (or none)");
    ui.line("  10 Under the hood        tree, copied nodes, step-by-step insert, hash table, memory");
    ui.line("  11 Check history         verify the seal chain");
    ui.line("  12 Admin tools           author, tags, import, export, expert command line");
    ui.line("  Type ? at any question to see this help. 0 or Enter goes back.");
}

}  // namespace console
