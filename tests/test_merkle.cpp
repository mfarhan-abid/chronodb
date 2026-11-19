// FNV-1a and Merkle tests — task T-03. 05_Testing §2 (basics row).
#include <cstdint>
#include <string>

#include "TestFramework.h"
#include "chronodb/Merkle.h"

TEST(fnv1a_empty_is_offset_basis) {
    CHECK_EQ(merkle::fnv1a(""), merkle::FNV_OFFSET_BASIS);
    CHECK_EQ(merkle::FNV_OFFSET_BASIS, 0xcbf29ce484222325ULL);
}

TEST(fnv1a_known_vectors) {
    // Published FNV-1a 64-bit test vectors.
    CHECK_EQ(merkle::fnv1a("a"), 0xaf63dc4c8601ec8cULL);
    CHECK_EQ(merkle::fnv1a("foobar"), 0x85944171f73967e8ULL);
}

TEST(fnv1a_seed_chains) {
    // Hashing "foo" then continuing with "bar" equals hashing "foobar" in one go.
    CHECK_EQ(merkle::fnv1a("bar", merkle::fnv1a("foo")), merkle::fnv1a("foobar"));
}

TEST(node_hash_changes_if_any_field_changes) {
    const std::uint64_t base = merkle::nodeHash("k", "v", false, 1, 2);
    CHECK_EQ(merkle::nodeHash("k", "v", false, 1, 2), base);      // deterministic
    CHECK(merkle::nodeHash("K", "v", false, 1, 2) != base);
    CHECK(merkle::nodeHash("k", "w", false, 1, 2) != base);
    CHECK(merkle::nodeHash("k", "v", true, 1, 2) != base);
    CHECK(merkle::nodeHash("k", "v", false, 9, 2) != base);
    CHECK(merkle::nodeHash("k", "v", false, 1, 9) != base);
    CHECK(merkle::nodeHash("k", "v", false, 2, 1) != base);      // left and right are not interchangeable
}

TEST(node_hash_is_unambiguous) {
    // Without length prefixes, key+value "ab"+"c" and "a"+"bc" would be the same byte stream.
    CHECK(merkle::nodeHash("ab", "c", false, 0, 0) != merkle::nodeHash("a", "bc", false, 0, 0));
}

TEST(seal_chains) {
    const std::uint64_t s1 = merkle::seal(0, 111, "clerk_ali", "SET a", 1000);
    const std::uint64_t s2 = merkle::seal(s1, 222, "clerk_ali", "SET b", 1060);
    // Changing anything in version 1 changes s1, and therefore s2 too.
    const std::uint64_t forged1 = merkle::seal(0, 999, "clerk_ali", "SET a", 1000);
    CHECK(forged1 != s1);
    CHECK(merkle::seal(forged1, 222, "clerk_ali", "SET b", 1060) != s2);
    CHECK(merkle::seal(0, 111, "night_user", "SET a", 1000) != s1);
    CHECK(merkle::seal(0, 111, "clerk_ali", "fix typo", 1000) != s1);
    CHECK(merkle::seal(0, 111, "clerk_ali", "SET a", 1001) != s1);
}
