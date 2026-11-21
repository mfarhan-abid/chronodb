#pragma once
// ConsoleUI — small toolkit for the friendly console menu (CON-02). Interface layer only: it reads answers from an
// std::istream and writes to an std::ostream, so every screen can be tested with string streams.
// Style matches the GUI: monochrome only (bold, normal, dim grey, inverse); plain mode prints no ANSI codes at all.
// Every invalid answer gets a clear reason and the question is asked again; end of input (Ctrl+D) ends cleanly.

#include <cstddef>
#include <istream>
#include <ostream>
#include <string>

#include "chronodb/DynamicArray.h"

namespace console {

/// One menu line: what to type (key), the label, a one-line hint; disabled items show their reason.
struct MenuItem {
    std::string key;
    std::string label;
    std::string hint;
    bool enabled;
    std::string reason;
};

class ConsoleUI {
public:
    /// Binds the toolkit to the streams. plain = no ANSI codes, no screen clearing.
    ConsoleUI(std::istream& in, std::ostream& out, bool plain);

    bool plain() const { return plainMode; }
    void setPlain(bool on) { plainMode = on; }
    bool tips() const { return tipsOn; }
    void setTips(bool on) { tipsOn = on; }
    /// True once the input has ended (Ctrl+D or the end of a test script).
    bool ended() const { return inputEnded; }
    std::ostream& out() { return os; }
    /// Called when the user types "?" at any question (shows Help), then the question is asked again.
    void setHelp(void (*fn)(void*), void* context) { helpFn = fn; helpContext = context; }

    // ---- styles (no-ops in plain mode)
    std::string bold(const std::string& s) const;
    std::string dim(const std::string& s) const;
    std::string inverse(const std::string& s) const;
    /// Shortens s to at most width characters with "…" ("..." in plain mode). O(len).
    std::string shorten(const std::string& s, std::size_t width) const;

    // ---- output
    void clear();                                             // clears the screen (not in plain mode)
    void box(const std::string& text);                        // boxed one-line title
    void header(const std::string& title, const std::string& status);
    void line(const std::string& text = "");
    void ok(const std::string& text);
    void warn(const std::string& text);
    void err(const std::string& text);
    void tip(const std::string& text);                        // one sentence in data-structure terms (can be off)

    // ---- input (all return false / -1 when cancelled or when the input has ended)
    /// Reads one trimmed line; handles "?" (help). False at end of input.
    bool readLine(std::string& answer);
    /// Numbered menu; accepts the key or the first letters of a label. Returns the item index, or -1 for 0 / Enter.
    int menu(const std::string& title, const DynamicArray<MenuItem>& items);
    /// Free text with an example and a default; empty answer = default, or cancel when there is no default.
    bool ask(const std::string& prompt, const std::string& example, const std::string& def, std::string& answer);
    /// Whole number in [min, max]; def < min means "no default" (empty answer cancels).
    bool askNumber(const std::string& prompt, int min, int max, int def, int& answer);
    /// y / n with a default; end of input counts as "no".
    bool askYesNo(const std::string& prompt, bool defaultYes);
    /// Numbered list (first 15 shown). Returns the index, -2 when a new value was typed (allowNew), -1 to cancel.
    int pickFromList(const std::string& title, const DynamicArray<std::string>& items, bool allowNew, std::string& typed);
    /// "Press Enter to go back" (skipped in plain mode, where nothing is cleared).
    void pressEnter();
    /// Aligned table, long cells shortened, 15 rows per page with [n]ext / [p]revious / Enter.
    void table(const DynamicArray<std::string>& columns, const DynamicArray<DynamicArray<std::string>>& rows);

private:
    std::istream& is;
    std::ostream& os;
    bool plainMode;
    bool tipsOn = true;
    bool inputEnded = false;
    void (*helpFn)(void*) = nullptr;
    void* helpContext = nullptr;
};

}  // namespace console
