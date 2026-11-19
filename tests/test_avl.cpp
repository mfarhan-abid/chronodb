// Unit tests for the persistent AVL — owner: Hamza (T-04, T-05). AC-01, AC-04 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-01.
TEST(set_then_get) {
    SKIP("enable when T-04 is done");
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1");
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));
}

// TODO(Hamza, T-04/T-05): write these yourself:
//   update_overwrites_in_new_version     (AC-01)
//   rotation_ll / rotation_rr / rotation_lr / rotation_rl  (sorted inserts 1,2,3,... force each case)
//   height_stays_within_avl_bound        (height <= 1.44*log2(n+2))
//   delete_then_get_nil                  (AC-04)
//   delete_keeps_history                 (AC-04)
//   delete_then_readd                    (AC-04)
//   delete_absent_key_found_false        (T-05)
//   very_long_key_10000_chars            (NFR-07)
