#pragma once
// Clock — real time, or a fixed simulated time that advances 60 s per change (D-11, FR-20).
// Owner: Shivam (T-08; CLOCK command behaviour T-23). Contract: TRD §5.5.

#include <string>

class Clock {
public:
    /// Real time, or the simulated time (+60 s per change). O(1).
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
    // TODO(Shivam, T-08): fixed flag and the simulated time. Decide (with T-23) where "clock cannot move
    // backwards" is enforced and whether now() itself advances the simulated time (uncertain in TRD §5.5).
};
