// HashTable tests — owner: Shivam (T-08). AC-11 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/HashTable.h"

// Example test (pattern only) — every key survives resizing.
TEST(resize_keeps_all) {
    SKIP("enable when T-08 is done");
    HashTable h;
    for (int i = 0; i < 1000; ++i) h.put("key" + std::to_string(i), std::to_string(i));
    CHECK_EQ(h.size(), 1000u);
    CHECK(h.loadFactor() <= 0.75);
    std::string out;
    for (int i = 0; i < 1000; ++i) {
        CHECK(h.get("key" + std::to_string(i), out));
        CHECK_EQ(out, std::to_string(i));
    }
}

// TODO(Shivam, T-08): write these yourself:
//   hash_matches_tree_random_100k   (AC-11: through ChronoDB, after every command, fixed seed)
//   collisions_still_correct        (force collisions, e.g. a tiny bucket count or a test-only hash)
//   erase_then_get_fails
//   put_overwrites_existing
