#pragma once
// HashTable — latest value of every live key at head (fast-path GET).
// Owner: Shivam (T-08). Contract: TRD §5.5. D-10: separate chaining, FNV-1a, max load 0.75, double + rehash.
// Invariant H-1: after every completed command, get(k) agrees with pavl::get(rootOf(head), k).

#include <cstddef>
#include <string>

class HashTable {
public:
    /// Creates an empty table with a small initial bucket count. O(1).
    HashTable();

    /// Frees every bucket and entry. O(buckets + n).
    ~HashTable();

    HashTable(const HashTable&) = delete;            // owns memory: copying disabled (04_Implementation rule of three)
    HashTable& operator=(const HashTable&) = delete;

    /// Inserts or overwrites key; resizes when load factor would exceed 0.75. O(1) average, O(n) worst.
    void put(const std::string& key, const std::string& val);

    /// out = value of key; false if absent. O(1) average, O(n) worst (all keys in one chain).
    bool get(const std::string& key, std::string& out) const;

    /// Removes key; false if it was absent. O(1) average, O(n) worst.
    bool erase(const std::string& key);

    /// Removes every entry. O(buckets + n).
    void clear();

    /// Number of stored keys. O(1).
    std::size_t size() const;

    /// size() / bucket count. O(1).
    double loadFactor() const;

private:
    // TODO(Shivam, T-08): buckets (array of chain heads), entry count, bucket count, FNV-1a hash helper.
};
