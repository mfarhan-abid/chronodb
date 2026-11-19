#pragma once
// Did-you-mean for unknown commands (FR-24).
// Owner: Farhan (T-27). Contract: TRD §5.10. The edit-distance DP is core work (CLAUDE.md §2).

#include <cstddef>
#include <string>

namespace suggest {

/// Levenshtein distance by dynamic programming (insert / delete / substitute). O(|a|·|b|) time.
std::size_t editDistance(const std::string& a, const std::string& b);

/// out = the command closest to word if it is within 2 edits; false if none is. O(C·L²).
bool closest(const std::string& word, const char* const* commands, std::size_t n, std::string& out);

}  // namespace suggest
