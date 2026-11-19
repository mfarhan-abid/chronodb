#include "chronodb/Clock.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

// Task T-08 (D-11, FR-20).

namespace {

bool readNumber(const std::string& s, std::size_t pos, std::size_t len, int& out) {
    int v = 0;
    for (std::size_t i = pos; i < pos + len; ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    out = v;
    return true;
}

int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : days[month - 1];
}

}  // namespace

long long Clock::now() {
    if (fixed) {
        simulated += 60;     // each change happens one simulated minute after the previous one
        return simulated;
    }
    // Real time can differ in the same second; versions in the same second are fine for the <= binary search.
    return static_cast<long long>(
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

void Clock::setFixed(long long t) {
    fixed = true;
    simulated = t;
}

void Clock::useReal() {
    fixed = false;
}

bool Clock::isFixed() const {
    return fixed;
}

bool Clock::parse(const std::string& text, long long& out) {
    // Exactly "YYYY-MM-DD HH:MM", local time.
    if (text.size() != 16 || text[4] != '-' || text[7] != '-' || text[10] != ' ' || text[13] != ':') return false;
    int year = 0, month = 0, day = 0, hour = 0, minute = 0;
    if (!readNumber(text, 0, 4, year) || !readNumber(text, 5, 2, month) || !readNumber(text, 8, 2, day) ||
        !readNumber(text, 11, 2, hour) || !readNumber(text, 14, 2, minute)) {
        return false;
    }
    if (year < 1970 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month) || hour > 23 ||
        minute > 59) {
        return false;
    }
    std::tm tm{};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_isdst = -1;                       // let the library decide daylight saving
    const std::time_t t = std::mktime(&tm);
    if (t == static_cast<std::time_t>(-1)) return false;
    out = static_cast<long long>(t);
    return true;
}

std::string Clock::format(long long t) {
    const std::time_t tt = static_cast<std::time_t>(t);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    std::ostringstream os;
    os << std::put_time(&tm, "%Y-%m-%d %H:%M");
    return os.str();
}
