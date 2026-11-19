#pragma once
// DynamicArray<T> — our own growable array (replaces std::vector, TRD D-07).
// Task T-01. Contract: TRD §5.1. Header-only because it is a template.
//
// Design (decided at T-01):
//   - Three members: data (heap block), count (elements in use), cap (slots in the block).
//   - Lazy allocation: an empty array owns no memory. The first push_back allocates 4 slots;
//     after that the capacity doubles, so push_back is amortised O(1) (1 + 2 + 4 + ... + n/2 < n copies in total).
//   - Rule of three: destructor, deep-copy constructor and copy assignment, so two arrays never share a block.
//   - clear() and pop_back() keep the capacity and reset removed slots to T{} so strings release memory early.
//   - new T[n] needs T to be default-constructible; every type we store is.

#include <cassert>
#include <cstddef>
#include <utility>

template <typename T>
class DynamicArray {
public:
    /// Creates an empty array (no memory allocated yet). O(1).
    DynamicArray() : data(nullptr), count(0), cap(0) {}

    /// Frees all storage. O(n).
    ~DynamicArray() { delete[] data; }

    /// Deep copy: the copy owns its own block, sized exactly to other's elements. O(n).
    DynamicArray(const DynamicArray& other) : data(nullptr), count(other.count), cap(other.count) {
        if (cap > 0) {
            data = new T[cap];
            for (std::size_t i = 0; i < count; ++i) data[i] = other.data[i];
        }
    }

    /// Deep copy assignment; safe for self-assignment (a = a). O(n).
    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        // Build the new block first, so a failed allocation leaves *this unchanged.
        T* fresh = other.count > 0 ? new T[other.count] : nullptr;
        for (std::size_t i = 0; i < other.count; ++i) fresh[i] = other.data[i];
        delete[] data;
        data = fresh;
        count = other.count;
        cap = other.count;
        return *this;
    }

    /// Appends x; doubles capacity when full. Amortised O(1).
    void push_back(const T& x) {
        if (count == cap) {
            // x may be an element of this array (a.push_back(a[0])); copy it before grow() frees the old block.
            T copy = x;
            grow();
            data[count++] = std::move(copy);
            return;
        }
        data[count++] = x;
    }

    /// Removes the last element (precondition: !empty()). O(1).
    void pop_back() {
        assert(count > 0 && "pop_back on an empty DynamicArray");
        --count;
        data[count] = T{};
    }

    /// Element i (precondition: i < size()). O(1).
    T& operator[](std::size_t i) {
        assert(i < count && "DynamicArray index out of range");
        return data[i];
    }

    /// Element i, read-only (precondition: i < size()). O(1).
    const T& operator[](std::size_t i) const {
        assert(i < count && "DynamicArray index out of range");
        return data[i];
    }

    /// Last element (precondition: !empty()). O(1).
    T& back() {
        assert(count > 0 && "back on an empty DynamicArray");
        return data[count - 1];
    }

    /// Number of stored elements. O(1).
    std::size_t size() const { return count; }

    /// Slots allocated (for the growth test and the report). O(1). Added at T-01.
    std::size_t capacity() const { return cap; }

    /// True when size() == 0. O(1).
    bool empty() const { return count == 0; }

    /// Removes all elements; KEEPS the capacity so the array can be refilled without reallocating. O(n).
    void clear() {
        for (std::size_t i = 0; i < count; ++i) data[i] = T{};
        count = 0;
    }

private:
    /// Moves the elements into a block twice as big (4 slots for the first allocation). O(n).
    void grow() {
        const std::size_t newCap = cap == 0 ? 4 : cap * 2;
        T* fresh = new T[newCap];
        for (std::size_t i = 0; i < count; ++i) fresh[i] = std::move(data[i]);
        delete[] data;
        data = fresh;
        cap = newCap;
    }

    T* data;
    std::size_t count;
    std::size_t cap;
};
