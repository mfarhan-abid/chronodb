#pragma once
// PointerSet — set of node pointers using open addressing + linear probing (contrast with HashTable's chaining).
// Task T-15. Contract: TRD §5.4. Used by TREE --compare, EXPORT and VERIFY ALL.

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
    /// Slot index for p: the address bits are mixed first, because aligned addresses end in zero bits. O(1).
    std::size_t slotOf(const void* p) const;
    /// Doubles the capacity and re-inserts every pointer. O(capacity).
    void grow();

    const void** slots = nullptr;   // nullptr = empty slot (so nullptr itself is never stored)
    std::size_t capacity = 0;       // always a power of two
    std::size_t count = 0;
};
