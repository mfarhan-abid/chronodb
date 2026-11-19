#pragma once
// Ansi — colour helper (D-14). All colour goes through this class, so COLOR OFF gives clean text
// for golden tests (NFR-09). Scaffolding written at T-00 (allowed by CLAUDE.md §2). Header-only.

#include <string>

class Ansi {
public:
    /// Creates the helper with colour on or off. O(1).
    explicit Ansi(bool on) : enabled(on) {}

    /// Turns colour on or off (COLOR ON|OFF). O(1).
    void set(bool on) { enabled = on; }

    /// True if colour is on. O(1).
    bool on() const { return enabled; }

    /// Added (+) and new nodes. O(len).
    std::string green(const std::string& s) const { return wrap("32", s); }
    /// Deleted (-) and errors. O(len).
    std::string red(const std::string& s) const { return wrap("31", s); }
    /// Changed (~). O(len).
    std::string yellow(const std::string& s) const { return wrap("33", s); }
    /// Shared nodes. O(len).
    std::string grey(const std::string& s) const { return wrap("90", s); }
    /// Headings and info. O(len).
    std::string cyan(const std::string& s) const { return wrap("36", s); }
    /// Version numbers. O(len).
    std::string bold(const std::string& s) const { return wrap("1", s); }

    // Symbols (PRD §11): Unicode with colour on, plain ASCII with colour off. Added at T-00.
    /// Success mark: "✔" or "OK". O(1).
    std::string okMark() const { return enabled ? green("✔") : "OK"; }
    /// Error mark: "✖" or "ERR". O(1).
    std::string errMark() const { return enabled ? red("✖") : "ERR"; }
    /// Trace step arrow: "→" or "->". O(1).
    std::string arrow() const { return enabled ? std::string("→") : "->"; }
    /// Separator in the prompt and stats lines: " · " or " | ". O(1).
    std::string dot() const { return enabled ? std::string(" · ") : " | "; }

private:
    std::string wrap(const char* code, const std::string& s) const {
        if (!enabled) return s;
        return std::string("\x1b[") + code + "m" + s + "\x1b[0m";
    }

    bool enabled;
};
