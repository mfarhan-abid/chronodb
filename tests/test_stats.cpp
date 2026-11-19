// STATS tests — owner: Farhan (T-21). AC-26 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/ChronoDB.h"

// Example test (pattern only) — copy-everything = sum of live keys over versions.
TEST(hand_computed_ratio) {
    ChronoDB db;
    db.set("a", "1");            // v1: 1 live key
    db.set("b", "2");            // v2: 2 live keys
    db.set("a", "3");            // v3: 2 live keys
    const StatsReport r = db.stats();
    CHECK_EQ(r.copyEverythingNodes, 5u);   // 1 + 2 + 2
    CHECK_EQ(r.liveKeys, 2u);
}

TEST(stats_empty_db) {
    ChronoDB db;
    const StatsReport r = db.stats();
    CHECK_EQ(r.versions, 1);
    CHECK_EQ(r.liveKeys + r.nodesAllocated + r.copyEverythingNodes, 0u);
}

TEST(rollback_counts_for_copy_everything_but_allocates_nothing) {
    ChronoDB db;
    db.set("a", "1");            // live 1
    db.set("b", "2");            // live 2
    const std::size_t nodes = db.stats().nodesAllocated;
    db.rollback("v2");           // live 2: copy-everything would copy 2 nodes, we copy 0
    CHECK_EQ(db.stats().copyEverythingNodes, 5u);
    CHECK_EQ(db.stats().nodesAllocated, nodes);
}

// TODO(T-21): the visual memory meter output (golden text, COLOR OFF)
