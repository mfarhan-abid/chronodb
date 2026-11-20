#include "chronodb/HashViz.h"

#include <iomanip>
#include <sstream>
#include <string>

// Task T-20 (FR-19). Read-only drawing of the head hash table.
//   1. A summary line (keys, buckets, load factor, longest chain).
//   2. Small tables (<= 64 buckets): one row per non-empty bucket with its chain. Big tables: the 10 longest chains.
//   3. A histogram: how many buckets have a chain of length 0, 1, 2, ...
// The chain lengths in (3) add up to the number of keys (AC-19), and its last row is the longest chain (= STATS).

namespace {

const std::size_t SMALL_TABLE = 64;
const std::size_t TOP_CHAINS = 10;
const std::size_t BAR_WIDTH = 40;

std::string shorten(const std::string& key) {
    return key.size() <= 20 ? key : key.substr(0, 20) + "...";
}

void printChain(std::ostream& out, const HashTable& table, std::size_t bucket, const Ansi& ansi) {
    DynamicArray<std::string> keys;
    table.bucketKeys(bucket, keys);
    out << "  [" << std::setw(4) << bucket << "] ";
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i > 0) out << ' ' << ansi.arrow() << ' ';
        out << (keys.size() > 1 ? ansi.yellow(shorten(keys[i])) : shorten(keys[i]));   // collisions in yellow
    }
    out << '\n';
}

}  // namespace

void hashViz(std::ostream& out, const HashTable& table, const Ansi& ansi) {
    const std::size_t buckets = table.bucketCount();
    const std::size_t longest = table.longestChain();
    std::ostringstream load;
    load << std::fixed << std::setprecision(2) << table.loadFactor();
    out << ansi.cyan("hash table") << ' ' << table.size() << (table.size() == 1 ? " key" : " keys") << ansi.dot() << buckets << " buckets"
        << ansi.dot() << "load " << load.str() << ansi.dot() << "longest chain " << longest << '\n';
    if (table.size() == 0) {
        out << "(no keys)\n";
        return;
    }

    if (buckets <= SMALL_TABLE) {
        for (std::size_t b = 0; b < buckets; ++b) {
            if (table.chainLength(b) > 0) printChain(out, table, b, ansi);
        }
    } else {
        // Pick the 10 longest chains with repeated selection: O(10 * buckets), no sorting library needed.
        out << "the " << TOP_CHAINS << " longest chains:\n";
        DynamicArray<std::size_t> chosen;
        for (std::size_t k = 0; k < TOP_CHAINS; ++k) {
            std::size_t best = buckets;
            for (std::size_t b = 0; b < buckets; ++b) {
                bool taken = false;
                for (std::size_t c = 0; c < chosen.size(); ++c) if (chosen[c] == b) taken = true;
                if (taken || table.chainLength(b) == 0) continue;
                if (best == buckets || table.chainLength(b) > table.chainLength(best)) best = b;
            }
            if (best == buckets) break;
            chosen.push_back(best);
            printChain(out, table, best, ansi);
        }
    }

    // Histogram of chain lengths.
    DynamicArray<std::size_t> histogram;
    for (std::size_t len = 0; len <= longest; ++len) histogram.push_back(0);
    for (std::size_t b = 0; b < buckets; ++b) ++histogram[table.chainLength(b)];
    std::size_t most = 0;
    for (std::size_t len = 0; len < histogram.size(); ++len) if (histogram[len] > most) most = histogram[len];
    out << "chain length " << ansi.arrow() << " buckets\n";
    const std::string block = ansi.on() ? "█" : "#";
    for (std::size_t len = 0; len < histogram.size(); ++len) {
        const std::size_t width = most == 0 ? 0 : (histogram[len] * BAR_WIDTH + most - 1) / most;
        std::string bar;
        for (std::size_t i = 0; i < width; ++i) bar += block;
        out << "  " << std::setw(3) << len << " | " << ansi.cyan(bar) << ' ' << histogram[len] << '\n';
    }
}
