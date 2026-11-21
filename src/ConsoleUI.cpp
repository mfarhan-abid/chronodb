#include "chronodb/ConsoleUI.h"

// CON-02: the console toolkit. Interface layer only (no data structure is touched here).

namespace console {

namespace {

const std::size_t PAGE = 15;

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return r;
}

// Visible width of a UTF-8 string (counts code points, not bytes).
std::size_t width(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n;
    return n;
}

std::string pad(const std::string& s, std::size_t w) {
    const std::size_t have = width(s);
    return have >= w ? s : s + std::string(w - have, ' ');
}

bool parseInt(const std::string& s, int& out) {
    if (s.empty() || s.size() > 9) return false;
    std::size_t i = 0;
    bool negative = false;
    if (s[0] == '-') { negative = true; i = 1; if (s.size() == 1) return false; }
    int v = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    out = negative ? -v : v;
    return true;
}

}  // namespace

ConsoleUI::ConsoleUI(std::istream& in, std::ostream& out, bool plain) : is(in), os(out), plainMode(plain) {}

std::string ConsoleUI::bold(const std::string& s) const { return plainMode ? s : "\x1b[1m" + s + "\x1b[0m"; }
std::string ConsoleUI::dim(const std::string& s) const { return plainMode ? s : "\x1b[2m" + s + "\x1b[0m"; }
std::string ConsoleUI::inverse(const std::string& s) const { return plainMode ? s : "\x1b[7m" + s + "\x1b[0m"; }

std::string ConsoleUI::shorten(const std::string& s, std::size_t w) const {
    if (width(s) <= w) return s;
    const std::string dots = plainMode ? "..." : "\xE2\x80\xA6";
    const std::size_t keep = w > width(dots) ? w - width(dots) : 0;
    std::string r;
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if ((c & 0xC0) != 0x80) { if (n == keep) break; ++n; }
        r += s[i];
    }
    return r + dots;
}

void ConsoleUI::clear() {
    if (!plainMode) os << "\x1b[2J\x1b[H";
}

void ConsoleUI::box(const std::string& text) {
    const std::size_t w = width(text) + 4;
    std::string bar;
    for (std::size_t i = 0; i < w; ++i) bar += plainMode ? "-" : "\xE2\x94\x80";
    if (plainMode) {
        os << "+" << bar << "+\n|  " << text << "  |\n+" << bar << "+\n";
    } else {
        os << "\xE2\x95\xAD" << bar << "\xE2\x95\xAE\n\xE2\x94\x82  " << bold(text) << "  \xE2\x94\x82\n\xE2\x95\xB0" << bar << "\xE2\x95\xAF\n";
    }
}

void ConsoleUI::header(const std::string& title, const std::string& status) {
    clear();
    box(title);
    os << "  " << dim(status) << "\n\n";
}

void ConsoleUI::line(const std::string& text) { os << text << '\n'; }
void ConsoleUI::ok(const std::string& text) { os << bold(plainMode ? "OK " : "\xE2\x9C\x94 ") << text << '\n'; }
void ConsoleUI::warn(const std::string& text) { os << bold(plainMode ? "NOTE " : "! ") << text << '\n'; }
void ConsoleUI::err(const std::string& text) { os << inverse(plainMode ? "ERR" : " \xE2\x9C\x96 ") << ' ' << text << '\n'; }
void ConsoleUI::tip(const std::string& text) {
    if (tipsOn) os << dim("  tip: " + text) << '\n';
}

bool ConsoleUI::readLine(std::string& answer) {
    while (true) {
        if (inputEnded) return false;
        std::string raw;
        if (!std::getline(is, raw)) {
            inputEnded = true;
            os << '\n';
            return false;
        }
        answer = trim(raw);
        if (answer == "?" && helpFn != nullptr) {
            helpFn(helpContext);
            os << "Your answer: " << std::flush;
            continue;
        }
        return true;
    }
}

int ConsoleUI::menu(const std::string& title, const DynamicArray<MenuItem>& items) {
    os << bold(title) << '\n';
    std::size_t labelW = 0;
    for (std::size_t i = 0; i < items.size(); ++i) if (width(items[i].label) > labelW) labelW = width(items[i].label);
    bool hasZero = false;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const MenuItem& m = items[i];
        if (m.key == "0") hasZero = true;
        std::string text = "  " + pad(m.key, 3) + pad(m.label, labelW + 3) + m.hint;
        if (!m.enabled) text = "  " + pad(m.key, 3) + pad(m.label, labelW + 3) + "(" + m.reason + ")";
        os << (m.enabled ? text : dim(text)) << '\n';
    }
    if (!hasZero) os << dim("  0  Back") << '\n';
    while (true) {
        os << "\nChoose: " << std::flush;
        std::string a;
        if (!readLine(a)) return -1;
        if (a.empty() || (a == "0" && !hasZero)) return -1;
        int found = -1, matches = 0;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (lower(items[i].key) == lower(a)) { found = static_cast<int>(i); matches = 1; break; }
        }
        if (found < 0) {
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (lower(items[i].label).compare(0, a.size(), lower(a)) == 0) { found = static_cast<int>(i); ++matches; }
            }
        }
        if (matches == 0) { err("\"" + a + "\" is not on the menu. Type a number from the list, or ? for help."); continue; }
        if (matches > 1) { err("Several items start with \"" + a + "\". Type the number instead."); continue; }
        if (!items[static_cast<std::size_t>(found)].enabled) { warn(items[static_cast<std::size_t>(found)].reason); continue; }
        return found;
    }
}

bool ConsoleUI::ask(const std::string& prompt, const std::string& example, const std::string& def, std::string& answer) {
    os << prompt;
    if (!example.empty()) os << dim(" (e.g. " + example + ")");
    if (!def.empty()) os << " [" << def << "]";
    os << ": " << std::flush;
    if (!readLine(answer)) return false;
    if (answer.empty()) {
        if (def.empty()) return false;
        answer = def;
    }
    return true;
}

bool ConsoleUI::askNumber(const std::string& prompt, int min, int max, int def, int& answer) {
    while (true) {
        os << prompt << dim(" (" + std::to_string(min) + "-" + std::to_string(max) + ")");
        if (def >= min) os << " [" << def << "]";
        os << ": " << std::flush;
        std::string a;
        if (!readLine(a)) return false;
        if (a.empty()) {
            if (def < min) return false;
            answer = def;
            return true;
        }
        int v = 0;
        if (!parseInt(a, v)) { err("\"" + a + "\" is not a whole number. Please type a number from " + std::to_string(min) + " to " + std::to_string(max) + "."); continue; }
        if (v < min || v > max) { err(std::to_string(v) + " is out of range. Please type a number from " + std::to_string(min) + " to " + std::to_string(max) + "."); continue; }
        answer = v;
        return true;
    }
}

bool ConsoleUI::askYesNo(const std::string& prompt, bool defaultYes) {
    while (true) {
        os << prompt << (defaultYes ? " [Y/n]: " : " [y/N]: ") << std::flush;
        std::string a;
        if (!readLine(a)) return false;
        const std::string l = lower(a);
        if (l.empty()) return defaultYes;
        if (l == "y" || l == "yes") return true;
        if (l == "n" || l == "no") return false;
        err("Please answer y (yes) or n (no).");
    }
}

int ConsoleUI::pickFromList(const std::string& title, const DynamicArray<std::string>& items, bool allowNew, std::string& typed) {
    os << bold(title) << '\n';
    const std::size_t shown = items.size() < PAGE ? items.size() : PAGE;
    for (std::size_t i = 0; i < shown; ++i) os << "  " << pad(std::to_string(i + 1), 4) << items[i] << '\n';
    if (items.size() > shown) os << dim("  ... and " + std::to_string(items.size() - shown) + " more (type the full name)") << '\n';
    if (items.empty()) os << dim("  (the list is empty)") << '\n';
    while (true) {
        os << (allowNew ? "Number, or type a new one" : "Number (or type the name)") << dim(" [Enter = back]") << ": " << std::flush;
        std::string a;
        if (!readLine(a)) return -1;
        if (a.empty() || a == "0") return -1;
        int n = 0;
        if (parseInt(a, n)) {
            if (n >= 1 && static_cast<std::size_t>(n) <= items.size()) return n - 1;
            err("Please pick a number from 1 to " + std::to_string(items.size()) + ".");
            continue;
        }
        for (std::size_t i = 0; i < items.size(); ++i) if (items[i] == a) return static_cast<int>(i);
        if (allowNew) {
            typed = a;
            return -2;
        }
        err("\"" + a + "\" is not in the list.");
    }
}

void ConsoleUI::pressEnter() {
    if (plainMode || inputEnded) return;
    os << dim("\nPress Enter to go back") << std::flush;
    std::string ignored;
    readLine(ignored);
}

void ConsoleUI::table(const DynamicArray<std::string>& columns, const DynamicArray<DynamicArray<std::string>>& rows) {
    const std::size_t cols = columns.size();
    DynamicArray<std::size_t> w;
    for (std::size_t c = 0; c < cols; ++c) {
        std::size_t m = width(columns[c]);
        for (std::size_t r = 0; r < rows.size(); ++r) if (c < rows[r].size() && width(rows[r][c]) > m) m = width(rows[r][c]);
        const std::size_t cap = c + 1 == cols ? 44 : 26;
        w.push_back(m > cap ? cap : m);
    }
    if (rows.empty()) { line(dim("  (nothing to show)")); return; }
    std::size_t page = 0;
    const std::size_t pages = (rows.size() + PAGE - 1) / PAGE;
    while (true) {
        std::string head = "  ";
        for (std::size_t c = 0; c < cols; ++c) head += pad(columns[c], w[c] + 2);
        line(bold(head));
        for (std::size_t r = page * PAGE; r < rows.size() && r < (page + 1) * PAGE; ++r) {
            std::string text = "  ";
            for (std::size_t c = 0; c < cols; ++c) text += pad(shorten(c < rows[r].size() ? rows[r][c] : "", w[c]), w[c] + 2);
            line(text);
        }
        if (pages <= 1) return;
        os << dim("  page " + std::to_string(page + 1) + " of " + std::to_string(pages) + "   [n]ext  [p]revious  [Enter] back") << ": " << std::flush;
        std::string a;
        if (!readLine(a) || a.empty()) return;
        const std::string l = lower(a);
        if (l == "n" && page + 1 < pages) ++page;
        else if (l == "p" && page > 0) --page;
        else if (l != "n" && l != "p") err("Type n, p, or just press Enter.");
    }
}

}  // namespace console
