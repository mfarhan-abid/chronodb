// VersionTable and Clock tests — task T-08 (rollback tests: T-12). AC-07 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/Clock.h"
#include "chronodb/Merkle.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/VersionTable.h"

TEST(v0_exists_and_is_empty) {
    VersionTable vt;
    CHECK(vt.exists(0));
    CHECK_EQ(vt.head(), 0);
    CHECK(vt.rootOf(0) == nullptr);
    CHECK_EQ(vt.info(0).author, std::string("system"));
    CHECK(!vt.exists(1));
    CHECK(!vt.exists(-1));
}

TEST(commit_returns_ids_and_metadata) {
    NodePool pool;
    VersionTable vt;
    const AVLNode* r1 = pavl::insert(pool, nullptr, "a", "1", 1);
    CHECK_EQ(vt.commit(r1, "clerk_ali", "SET a", 1000, 1, 1), 1);
    const AVLNode* r2 = pavl::insert(pool, r1, "b", "2", 2);
    CHECK_EQ(vt.commit(r2, "prof_khan", "SET b", 1060, 2, 2), 2);
    CHECK_EQ(vt.head(), 2);
    CHECK(vt.rootOf(1) == r1);
    const VersionInfo& i = vt.info(2);
    CHECK_EQ(i.author, std::string("prof_khan"));
    CHECK_EQ(i.message, std::string("SET b"));
    CHECK_EQ(i.time, 1060LL);
    CHECK_EQ(i.liveKeys, 2u);
    CHECK_EQ(i.parent, 1);
    CHECK_EQ(i.rootHash, r2->hash);
    CHECK_EQ(i.seal, merkle::seal(vt.info(1).seal, r2->hash, "prof_khan", "SET b", 1060));
}

TEST(seals_intact_after_many_commits) {
    NodePool pool;
    VersionTable vt;
    const AVLNode* r = nullptr;
    for (int v = 1; v <= 500; ++v) {
        r = pavl::insert(pool, r, "k" + std::to_string(v % 50), std::to_string(v), v);
        vt.commit(r, "a", "m", 1000 + v * 60, 0, 0);
    }
    CHECK_EQ(vt.firstBrokenSeal(), -1);
}

#ifdef CHRONODB_DEMO_TOOLS
TEST(forged_root_breaks_its_seal) {
    NodePool pool;
    VersionTable vt;
    const AVLNode* r1 = pavl::insert(pool, nullptr, "a", "1", 1);
    vt.commit(r1, "x", "v1", 100, 1, 1);
    const AVLNode* r2 = pavl::insert(pool, r1, "b", "2", 2);
    vt.commit(r2, "x", "v2", 160, 2, 2);
    vt.commit(r2, "x", "v3", 220, 2, 0);
    const AVLNode* forged = pavl::insert(pool, r2, "b", "999", 2);   // new nodes, nothing modified
    vt.forgeRootForDemo(2, forged);
    CHECK_EQ(vt.firstBrokenSeal(), 2);
}
#endif

TEST(clock_parse_and_format) {
    long long t = 0;
    CHECK(Clock::parse("2026-11-20 09:00", t));
    CHECK_EQ(Clock::format(t), std::string("2026-11-20 09:00"));
    long long later = 0;
    CHECK(Clock::parse("2026-11-20 23:47", later));
    CHECK_EQ(later - t, 14LL * 3600 + 47 * 60);
    CHECK(Clock::parse("2028-02-29 12:00", t));          // leap day
    CHECK(!Clock::parse("2026-13-40 10:00", t));         // 05_Testing §3
    CHECK(!Clock::parse("2026-02-29 12:00", t));         // not a leap year
    CHECK(!Clock::parse("2026-11-20 24:00", t));
    CHECK(!Clock::parse("2026-11-20 9:00", t));
    CHECK(!Clock::parse("yesterday", t));
}

TEST(fixed_clock_advances_one_minute_per_change) {
    Clock c;
    CHECK(!c.isFixed());
    long long start = 0;
    Clock::parse("2026-11-20 09:00", start);
    c.setFixed(start);
    CHECK(c.isFixed());
    CHECK_EQ(c.now(), start + 60);
    CHECK_EQ(c.now(), start + 120);
    c.useReal();
    CHECK(!c.isFixed());
    CHECK(c.now() > 1700000000LL);                       // a real date after 2023
}

// TODO(T-12): rollback_new_version_zero_nodes / rollback_v0 / later_versions_readable / hash_agrees_after_rollback
