#pragma once
// Clock — real time, or a fixed simulated time that advances 60 s per change (D-11, FR-20).
// Task T-08 (CLOCK command behaviour: T-23). Contract: TRD §5.5.
// Decision (T-08): with CLOCK "09:00" fixed, the first change gets 09:01, the next 09:02, ... (FR-20).

#include <string>

class Clock {
public:
    /// Time for a NEW version: system seconds, or (simulated) the clock advanced by 60 s. Call once per change. O(1).
    long long now();

    /// Fixes the simulated clock at t. O(1).
    void setFixed(long long t);

    /// Returns to the system clock. O(1).
    void useReal();

    /// True while the simulated clock is in use. O(1).
    bool isFixed() const;

    /// Parses "YYYY-MM-DD HH:MM" (local time) into seconds; false if malformed. O(1).
    static bool parse(const std::string& text, long long& out);

    /// Formats seconds as "YYYY-MM-DD HH:MM". O(1).
    static std::string format(long long t);

private:
    bool fixed = false;          // false = system clock
    long long simulated = 0;     // the last simulated time handed out (or the time CLOCK set)
};
