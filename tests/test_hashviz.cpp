// HASHVIZ tests — task T-20. AC-19 (05_Testing §2).
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/HashTable.h"
#include "chronodb/HashViz.h"

TEST(chain_sum_equals_size) {
    HashTable h;
    for (int i = 0; i < 100; ++i) h.put("k" + std::to_string(i), "v");
    std::size_t sum = 0;
    for (std::size_t b = 0; b < h.bucketCount(); ++b) sum += h.chainLength(b);
    CHECK_EQ(sum, h.size());
}

TEST(longest_matches_stats) {
    ChronoDB db;
    for (int i = 0; i < 300; ++i) db.set("k" + std::to_string(i), "v");
    CHECK_EQ(db.stats().longestChain, db.table().longestChain());
    Ansi ansi(false);
    std::ostringstream out;
    hashViz(out, db.table(), ansi);
    const std::string text = out.str();
    // The histogram's last row is the longest chain length.
    const std::string lastRow = "  " + std::string(db.table().longestChain() < 10 ? "  " : " ") +
                                std::to_string(db.table().longestChain()) + " | ";
    CHECK(text.find(lastRow) != std::string::npos);
    CHECK(text.find("the 10 longest chains:") != std::string::npos);   // 512 buckets: summary mode
}

TEST(hashviz_output_golden_small) {
    HashTable h;
    h.put("a", "1");
    h.put("b", "2");
    Ansi ansi(false);
    std::ostringstream out;
    hashViz(out, h, ansi);
    CHECK_EQ(out.str(), std::string(
        "hash table 2 keys | 8 buckets | load 0.25 | longest chain 1\n"
        "  [   4] a\n"
        "  [   5] b\n"
        "chain length -> buckets\n"
        "    0 | ######################################## 6\n"
        "    1 | ############## 2\n"));
}

TEST(empty_table) {
    HashTable h;
    Ansi ansi(false);
    std::ostringstream out;
    hashViz(out, h, ansi);
    CHECK_EQ(out.str(), std::string("hash table 0 keys | 8 buckets | load 0.00 | longest chain 0\n(no keys)\n"));
}
