// STATS tests — owner: Farhan (T-21). AC-26 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

// Example test (pattern only) — copy-everything = sum of live keys over versions.
TEST(hand_computed_ratio) {
    SKIP("enable when T-14 and T-21 are done");
    ChronoDB db;
    db.set("a", "1");            // v1: 1 live key
    db.set("b", "2");            // v2: 2 live keys
    db.set("a", "3");            // v3: 2 live keys
    const StatsReport r = db.stats();
    CHECK_EQ(r.copyEverythingNodes, 5u);   // 1 + 2 + 2
    CHECK_EQ(r.liveKeys, 2u);
}

// TODO(Farhan, T-21): write these yourself:
//   nodes_allocated_matches_pool / stats_empty_db / ratio_after_rollback (0 new nodes)
