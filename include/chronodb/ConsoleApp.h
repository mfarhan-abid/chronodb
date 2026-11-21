#pragma once
// ConsoleApp — the friendly menu console (CON-03). A NEW layer on top of the ChronoDB facade for people who have never
// used a command-line database: numbered menus that mirror the GUI, guided questions, plain-English results and one
// "tip" line per action. The old command line (CommandParser) stays as the engine for expert mode, import and trace.

#include <istream>
#include <ostream>
#include <string>

#include "chronodb/ChronoDB.h"
#include "chronodb/ConsoleUI.h"
#include "chronodb/DynamicArray.h"

namespace console {

class ConsoleApp {
public:
    /// plain = no ANSI codes / screen clearing (tests, old terminals).
    ConsoleApp(ChronoDB& db, std::istream& in, std::ostream& out, bool plain);
    /// Startup screen, then the main menu until 0 (Exit) or end of input. Returns 0.
    int run();

private:
    // main menu items (1..12, H)
    void viewAll();
    void addOrChange(const std::string& presetKey);
    void deleteKey(const std::string& presetKey);
    void search();
    void timeTravel();
    void compare();
    void history(const std::string& presetKey);
    void undoRedo();
    void group();
    void underTheHood();
    void verify();
    void admin();
    void help();

    // admin tools
    void tags();
    void importFile();
    void exportHtml();
    void expert();

    // helpers
    void startup();
    void loadSample();
    std::string status() const;
    void showHeader(const std::string& where);
    bool pickKey(const std::string& title, bool allowNew, std::string& key);
    bool pickVersion(const std::string& prompt, int def, int& version);
    void showVersions(int count);
    void tableAt(int version);
    void afterChange(int before, const std::string& what);
    std::string sep() const;
    static void helpThunk(void* self);

    ChronoDB& db;
    ConsoleUI ui;
    std::string author = "clerk_ali";
    bool inGroup = false;
    DynamicArray<std::string> staged;   // descriptions of the changes waiting in the open group
};

}  // namespace console
