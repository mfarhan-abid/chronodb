#include "chronodb/Suggest.h"

namespace suggest {

std::size_t editDistance(const std::string& a, const std::string& b) {
    // TODO(Farhan, T-27): Levenshtein DP (insert / delete / substitute); a row-only version uses O(|b|) space
    // (MENTOR_BRIEF 3.19). Placeholder returns "far away".
    (void)a; (void)b;
    return 1000;
}

bool closest(const std::string& word, const char* const* commands, std::size_t n, std::string& out) {
    // TODO(Farhan, T-27): the command with the smallest editDistance to word (case-insensitive), if it is <= 2.
    // AC-24: HISTRY -> HISTORY, DIF -> DIFF, XYZZY -> none.
    (void)word; (void)commands; (void)n; (void)out;
    return false;
}

}  // namespace suggest
