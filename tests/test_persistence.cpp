// Persistence tests — owner: Hamza (T-05). AC-02, AC-03 (05_Testing §2, §4).
#include <string>

#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — AC-02.
TEST(old_version_reads_old_value) {
    SKIP("enable when T-05 is done");
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* v2 = pavl::insert(pool, v1, "a", "2", 2);
    std::string out;
    CHECK(pavl::get(v1, "a", out));
    CHECK_EQ(out, std::string("1"));      // v1 must be untouched by the update that made v2
    CHECK(pavl::get(v2, "a", out));
    CHECK_EQ(out, std::string("2"));
}

// TODO(Hamza, T-05): write these yourself:
//   v0_empty
//   old_versions_unchanged_after_100k_updates  (AC-03, the most important test: fixed seed, snapshot versions,
//                                               100,000 more SET/DEL/ROLLBACK/UNDO, compare, then VERIFY ALL)
