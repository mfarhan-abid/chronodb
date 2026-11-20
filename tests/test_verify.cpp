// VERIFY / TAMPER tests — task T-26. AC-25 (05_Testing §2).
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/Merkle.h"

TEST(clean_intact) {
    ChronoDB db;
    db.set("a", "1");
    db.set("b", "2");
    int firstBroken = 0;
    const Status st = db.verify("ALL", firstBroken);
    CHECK(st.ok);
    CHECK_EQ(st.message, std::string("all 3 versions intact"));
    CHECK_EQ(firstBroken, -1);
    CHECK(db.verify("v1", firstBroken).ok);
}

TEST(empty_store_intact) {
    ChronoDB db;
    int firstBroken = 0;
    CHECK_EQ(db.verify("ALL", firstBroken).message, std::string("all 1 versions intact"));
}

#ifdef CHRONODB_DEMO_TOOLS
TEST(tamper_detected_first_broken) {
    ChronoDB db;
    for (int i = 0; i < 6; ++i) db.set("k" + std::to_string(i), std::to_string(i));
    CHECK(db.tamper("k2", "999", "@v3").ok);
    int firstBroken = 0;
    const Status st = db.verify("ALL", firstBroken);
    CHECK(!st.ok);
    CHECK_EQ(firstBroken, 3);
    CHECK_EQ(st.message, std::string("version v3 forged: its seal no longer matches its contents"));
    CHECK(db.verify("v2", firstBroken).ok);              // earlier seals unaffected
    CHECK(!db.verify("v3", firstBroken).ok);
    std::string out;
    bool found = false;
    db.getAt("k2", "v3", out, found);
    CHECK_EQ(out, std::string("999"));                   // the forgery is real in memory...
    db.get("k2", out);
    CHECK_EQ(out, std::string("2"));                     // ...but the head was not touched
}

TEST(tamper_refuses_head) {
    ChronoDB db;
    db.set("a", "1");
    CHECK_EQ(db.tamper("a", "2", "@head").message, std::string("TAMPER only forges past versions, not the head"));
}
#endif

TEST(merkle_changes_on_any_field) {
    CHECK(merkle::nodeHash("k", "v", false, 0, 0) != merkle::nodeHash("k", "v", true, 0, 0));
    CHECK(merkle::nodeHash("k", "v", false, 0, 0) != merkle::nodeHash("k", "w", false, 0, 0));
}

TEST(verify_after_history_ops) {
    ChronoDB db;
    db.set("a", "1");
    db.del("a");
    db.rollback("v1");
    db.undo();
    db.redo();
    db.begin();
    db.set("b", "2");
    db.commit("txn");
    int firstBroken = 0;
    CHECK(db.verify("ALL", firstBroken).ok);
}
