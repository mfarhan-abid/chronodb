// HashTable tests — task T-09. AC-11 (05_Testing §2).
#include <random>
#include <string>

#include "TestFramework.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/HashTable.h"

TEST(resize_keeps_all) {
    HashTable h;
    for (int i = 0; i < 1000; ++i) h.put("key" + std::to_string(i), std::to_string(i));
    CHECK_EQ(h.size(), 1000u);
    CHECK(h.loadFactor() <= 0.75);
    std::string out;
    bool all = true;
    for (int i = 0; i < 1000; ++i) {
        if (!h.get("key" + std::to_string(i), out) || out != std::to_string(i)) all = false;
    }
    CHECK(all);
}

TEST(hundred_thousand_keys) {
    HashTable h;
    const int n = 100000;
    for (int i = 0; i < n; ++i) h.put("k" + std::to_string(i), "v");
    CHECK_EQ(h.size(), static_cast<std::size_t>(n));
    CHECK(h.loadFactor() <= 0.75);
    CHECK(h.loadFactor() > 0.3);                     // doubling keeps it between 0.375 and 0.75 after growth
    CHECK(h.longestChain() < 20);                    // FNV-1a spreads keys well (a sanity bound, not a guarantee)
    std::string out;
    CHECK(h.get("k0", out));
    CHECK(h.get("k99999", out));
    CHECK(!h.get("k100000", out));
}

TEST(put_overwrites) {
    HashTable h;
    h.put("a", "1");
    h.put("a", "2");
    std::string out;
    CHECK(h.get("a", out));
    CHECK_EQ(out, std::string("2"));
    CHECK_EQ(h.size(), 1u);
}

TEST(erase_then_get_fails) {
    HashTable h;
    h.put("a", "1");
    h.put("b", "2");
    CHECK(h.erase("a"));
    CHECK(!h.erase("a"));
    std::string out;
    CHECK(!h.get("a", out));
    CHECK(h.get("b", out));
    CHECK_EQ(h.size(), 1u);
}

TEST(forced_collisions) {
    // 100 keys in 256 buckets: some buckets hold 2+ keys. Delete from the end and the head of the longest chain.
    HashTable h;
    const int n = 100;
    for (int i = 0; i < n; ++i) h.put("c" + std::to_string(i), std::to_string(i));
    std::size_t crowded = 0;
    for (std::size_t b = 0; b < h.bucketCount(); ++b) {
        if (h.chainLength(b) > h.chainLength(crowded)) crowded = b;
    }
    CHECK(h.chainLength(crowded) >= 2);
    DynamicArray<std::string> keys;
    h.bucketKeys(crowded, keys);
    const std::string last = keys[keys.size() - 1];
    const std::string first = keys[0];
    CHECK(h.erase(last));                            // end of the chain
    CHECK(h.erase(first));                           // head of the chain
    std::string out;
    CHECK(!h.get(last, out));
    CHECK(!h.get(first, out));
    bool othersIntact = true;
    for (int i = 0; i < n; ++i) {
        const std::string k = "c" + std::to_string(i);
        if (k != last && k != first && (!h.get(k, out) || out != std::to_string(i))) othersIntact = false;
    }
    CHECK(othersIntact);
    CHECK_EQ(h.size(), static_cast<std::size_t>(n - 2));
}

TEST(clear_then_reuse) {
    HashTable h;
    for (int i = 0; i < 100; ++i) h.put(std::to_string(i), "x");
    h.clear();
    CHECK_EQ(h.size(), 0u);
    std::string out;
    CHECK(!h.get("5", out));
    h.put("5", "y");
    CHECK(h.get("5", out));
}

TEST(longest_chain_matches_chain_lengths) {
    HashTable h;
    for (int i = 0; i < 500; ++i) h.put("x" + std::to_string(i), "v");
    std::size_t longest = 0, sum = 0;
    for (std::size_t b = 0; b < h.bucketCount(); ++b) {
        const std::size_t len = h.chainLength(b);
        sum += len;
        if (len > longest) longest = len;
        DynamicArray<std::string> keys;
        h.bucketKeys(b, keys);
        CHECK_EQ(keys.size(), len);
    }
    CHECK_EQ(sum, h.size());
    CHECK_EQ(h.longestChain(), longest);
}

TEST(empty_and_long_keys) {
    HashTable h;
    h.put("", "empty key");
    const std::string longKey(10000, 'z');
    h.put(longKey, "long");
    std::string out;
    CHECK(h.get("", out));
    CHECK_EQ(out, std::string("empty key"));
    CHECK(h.get(longKey, out));
    CHECK_EQ(out, std::string("long"));
}

namespace {
// H-1: every key in the key space reads the same through the hash table and through the head tree.
bool hashEqualsTree(const ChronoDB& db, int keySpace) {
    const AVLNode* root = db.versions().rootOf(db.versions().head());
    for (int k = 0; k < keySpace; ++k) {
        const std::string key = "k" + std::to_string(k);
        std::string fromHash, fromTree;
        const bool inHash = db.get(key, fromHash);
        const bool inTree = pavl::get(root, key, fromTree);
        if (inHash != inTree || (inHash && fromHash != fromTree)) return false;
    }
    return db.stats().liveKeys == pavl::liveCount(root);
}
}  // namespace

TEST(random_100k_hash_equals_tree) {
    // AC-11: 100,000 random commands incl. DEL, ROLLBACK, UNDO, REDO and transactions; fixed seed.
    std::mt19937 rng(424242);
    ChronoDB db;
    const int keySpace = 60;
    bool consistent = true;
    for (int i = 0; i < 100000; ++i) {
        const std::string key = "k" + std::to_string(rng() % keySpace);
        switch (rng() % 10) {
            case 0: db.del(key); break;
            case 1: db.rollback("v" + std::to_string(rng() % (db.versions().head() + 1))); break;
            case 2: db.undo(); break;
            case 3: db.redo(); break;
            case 4:
                db.begin();
                db.set(key, "t" + std::to_string(i));
                db.set("k" + std::to_string(rng() % keySpace), "u" + std::to_string(i));
                if (rng() % 3 == 0) db.abort(); else db.commit("");
                break;
            default: db.set(key, std::to_string(i)); break;
        }
        if (i % 500 == 0 && !hashEqualsTree(db, keySpace)) consistent = false;
    }
    CHECK(consistent);
    CHECK(hashEqualsTree(db, keySpace));
}
