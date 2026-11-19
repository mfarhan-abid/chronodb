#include "chronodb/Clock.h"

long long Clock::now() {
    // TODO(Shivam, T-08): system_clock seconds, or the simulated time (+60 s per change) (D-11).
    return 0;
}

void Clock::setFixed(long long t) {
    // TODO(Shivam, T-08): switch to the simulated clock at t (T-23: refuse to move backwards).
    (void)t;
}

void Clock::useReal() {
    // TODO(Shivam, T-08): switch back to the system clock.
}

bool Clock::isFixed() const {
    // TODO(Shivam, T-08): return the fixed flag.
    return false;
}

bool Clock::parse(const std::string& text, long long& out) {
    // TODO(Shivam, T-08): parse "YYYY-MM-DD HH:MM" as local time; reject "2026-13-40" etc. (05_Testing §3).
    (void)text; (void)out;
    return false;
}

std::string Clock::format(long long t) {
    // TODO(Shivam, T-08): local time as "YYYY-MM-DD HH:MM".
    (void)t;
    return "";
}
