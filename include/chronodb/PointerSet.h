#pragma once
// PointerSet — set of node pointers using open addressing + linear probing (contrast with HashTable's chaining).
// Owner: Hamza (T-15). Contract: TRD §5.4. Used by TREE --compare, EXPORT and VERIFY ALL.

#include <cstddef>

class PointerSet {
public:
    /// Creates an empty set with a small power-of-two capacity. O(1).
    PointerSet();

    /// Frees the slot array. O(1).
    ~PointerSet();

    PointerSet(const PointerSet&) = delete;           // owns memory: copying disabled (rule of three)
    PointerSet& operator=(const PointerSet&) = delete;

    /// Adds p; false if already present. Grows when the load factor gets high. O(1) expected.
    bool insert(const void* p);

    /// True if p is in the set. O(1) expected.
    bool contains(const void* p) const;

    /// Number of stored pointers. O(1).
    std::size_t size() const;

    /// Removes every pointer. O(capacity).
    void clear();

private:
    // TODO(Hamza, T-15): slot array, capacity, count, and a pointer-mixing hash (low address bits are often 0).
};
