// HASHVIZ tests — owner: Shivam (T-20). AC-19 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/HashTable.h"

// Example test (pattern only) — chain lengths add up to the key count.
TEST(chain_sum_equals_size) {
    SKIP("enable when T-09 is done");
    HashTable h;
    for (int i = 0; i < 100; ++i) h.put("k" + std::to_string(i), "v");
    std::size_t sum = 0;
    for (std::size_t b = 0; b < h.bucketCount(); ++b) sum += h.chainLength(b);
    CHECK_EQ(sum, h.size());
}

// TODO(Shivam, T-20): write these yourself:
//   longest_matches_stats / hashviz_output_golden (small table, COLOR OFF) / big_table_shows_summary
