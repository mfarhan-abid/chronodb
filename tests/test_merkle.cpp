// FNV-1a and Merkle tests — owner: Shivam (T-03). 05_Testing §2 (basics row).
#include <string>

#include "TestFramework.h"
#include "chronodb/Merkle.h"

// Example test (pattern only): FNV-1a of the empty string is the offset basis.
TEST(fnv1a_empty_is_offset_basis) {
    SKIP("enable when T-03 is done");
    CHECK_EQ(merkle::fnv1a(""), merkle::FNV_OFFSET_BASIS);
    CHECK(merkle::fnv1a("a") != merkle::fnv1a("b"));
}

// TODO(Shivam, T-03): write these yourself:
//   fnv1a_known_vectors (look up published FNV-1a 64 test vectors)
//   node_hash_changes_if_any_field_changes / seal_chains (changing an earlier seal changes later ones)
