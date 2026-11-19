#pragma once
// HashTable — head key -> value fast path, and (second instance) tag name -> version.
// Task T-09. Contract: TRD §5.6. D-10: separate chaining, FNV-1a, x2 at load 0.75.
// Invariant H-1: after every completed command, get(k) agrees with pavl::get(root of head, k).

#include <cstddef>
#include <string>

#include "chronodb/DynamicArray.h"

class HashTable {
public:
    /// Creates an empty table with a small initial bucket count. O(1).
    HashTable();

    /// Frees every bucket and entry. O(buckets + n).
    ~HashTable();

    HashTable(const HashTable&) = delete;            // owns memory: copying disabled (rule of three)
    HashTable& operator=(const HashTable&) = delete;

    /// Inserts or overwrites k; doubles + rehashes when load would exceed 0.75. O(1) average, O(n) worst.
    void put(const std::string& k, const std::string& v);

    /// out = value of k; false if absent. O(1) average, O(n) worst (every key in one chain).
    bool get(const std::string& k, std::string& out) const;

    /// Removes k; false if it was absent. O(1) average, O(n) worst.
    bool erase(const std::string& k);

    /// Removes every entry. O(buckets + n).
    void clear();

    /// Number of stored keys. O(1).
    std::size_t size() const;

    /// Number of buckets. O(1).
    std::size_t bucketCount() const;

    /// size() / bucketCount(). O(1).
    double loadFactor() const;

    /// Length of the longest chain (STATS, HASHVIZ). O(buckets + n), or O(1) if you keep it updated.
    std::size_t longestChain() const;

    /// Number of entries in one bucket (HASHVIZ). O(chain length).
    std::size_t chainLength(std::size_t bucket) const;

    /// Appends the keys stored in one bucket, in chain order (HASHVIZ, TAGS). O(chain length).
    void bucketKeys(std::size_t bucket, DynamicArray<std::string>& out) const;

private:
    struct Entry {                       // one link in a bucket's chain
        std::string key, value;
        Entry* next;
    };

    /// Bucket index of k: FNV-1a 64 masked to the (power-of-two) bucket count. O(L).
    std::size_t indexOf(const std::string& k) const;
    /// Doubles the bucket count and re-links every entry into its new bucket (no entry is copied). O(buckets + n).
    void grow();

    Entry** buckets = nullptr;           // array of chain heads (nullptr = empty bucket)
    std::size_t nBuckets = 0;
    std::size_t count = 0;
};
