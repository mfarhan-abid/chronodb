#include "chronodb/PointerSet.h"

#include <cstdint>

// Task T-15 (TRD §5.4, MENTOR_BRIEF 3.15): a set of pointers with OPEN ADDRESSING + LINEAR PROBING.
// All pointers live directly in one array of slots. To insert, hash the pointer to a slot; if it is taken, try the
// next slot, and the next, until an empty one (or the pointer itself) is found.
//   - Contrast with HashTable (separate chaining): no per-entry allocation and better cache locality, but probe
//     sequences grow long ("clustering") as the table fills, so we keep the load factor <= 0.5.
//   - We never delete single pointers (TREE --compare, EXPORT and VERIFY only add, then throw the set away), so we
//     avoid the awkward "tombstone slot" problem of deleting from an open-addressing table.

namespace {
const std::size_t INITIAL_CAPACITY = 16;

// Aligned addresses end in several zero bits; mix all bits so they spread over the table (MurmurHash3 finaliser).
std::uint64_t mix(const void* p) {
    std::uint64_t x = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(p));
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}
}  // namespace

PointerSet::PointerSet() : slots(new const void*[INITIAL_CAPACITY]()), capacity(INITIAL_CAPACITY), count(0) {}

PointerSet::~PointerSet() {
    delete[] slots;
}

std::size_t PointerSet::slotOf(const void* p) const {
    return static_cast<std::size_t>(mix(p)) & (capacity - 1);
}

void PointerSet::grow() {
    const void** old = slots;
    const std::size_t oldCapacity = capacity;
    capacity *= 2;
    slots = new const void*[capacity]();
    count = 0;
    for (std::size_t i = 0; i < oldCapacity; ++i) {
        if (old[i] != nullptr) insert(old[i]);
    }
    delete[] old;
}

bool PointerSet::insert(const void* p) {
    if (p == nullptr) return false;                        // nullptr marks empty slots, so it is never a member
    if ((count + 1) * 2 > capacity) grow();                // keep load <= 0.5 so probe runs stay short
    std::size_t i = slotOf(p);
    while (slots[i] != nullptr) {
        if (slots[i] == p) return false;                   // already present
        i = (i + 1) & (capacity - 1);                      // linear probe, wrapping around
    }
    slots[i] = p;
    ++count;
    return true;
}

bool PointerSet::contains(const void* p) const {
    if (p == nullptr) return false;
    std::size_t i = slotOf(p);
    while (slots[i] != nullptr) {                          // an empty slot ends the probe run: p is absent
        if (slots[i] == p) return true;
        i = (i + 1) & (capacity - 1);
    }
    return false;
}

std::size_t PointerSet::size() const {
    return count;
}

void PointerSet::clear() {
    for (std::size_t i = 0; i < capacity; ++i) slots[i] = nullptr;
    count = 0;
}
