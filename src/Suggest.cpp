#include "chronodb/Suggest.h"

#include "chronodb/DynamicArray.h"

// Task T-27 (FR-24, MENTOR_BRIEF 3.19): "did you mean" with the Levenshtein edit distance.
// dist[i][j] = edits to turn the first i letters of a into the first j letters of b:
//   dist[i][j] = min( dist[i-1][j] + 1          delete a[i-1]
//                     dist[i][j-1] + 1          insert b[j-1]
//                     dist[i-1][j-1] + (a[i-1] != b[j-1]) )   substitute (or keep)
// Only the previous row is needed, so we keep two rows: O(|a|*|b|) time, O(|b|) space.

namespace suggest {

namespace {
std::string upper(const std::string& s) {
    std::string r = s;
    for (char& c : r) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    }
    return r;
}
}  // namespace

std::size_t editDistance(const std::string& a, const std::string& b) {
    DynamicArray<std::size_t> prev, cur;
    for (std::size_t j = 0; j <= b.size(); ++j) {
        prev.push_back(j);                       // turning "" into b[0..j) takes j inserts
        cur.push_back(0);
    }
    for (std::size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;                              // turning a[0..i) into "" takes i deletes
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t substitute = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            const std::size_t remove = prev[j] + 1;
            const std::size_t insert = cur[j - 1] + 1;
            std::size_t best = substitute < remove ? substitute : remove;
            if (insert < best) best = insert;
            cur[j] = best;
        }
        prev = cur;
    }
    return prev[b.size()];
}

bool closest(const std::string& word, const char* const* commands, std::size_t n, std::string& out) {
    const std::string w = upper(word);
    std::size_t best = 3;                        // only suggestions within 2 edits count
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t d = editDistance(w, commands[i]);
        if (d < best) {
            best = d;
            out = commands[i];
        }
    }
    return best <= 2;
}

}  // namespace suggest
