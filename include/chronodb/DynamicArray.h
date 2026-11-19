#pragma once
// DynamicArray<T> — our own growable array (replaces std::vector, TRD D-07).
// Owner: Shivam (T-01). Contract: TRD §5.1. Header-only because it is a template.

#include <cstddef>

template <typename T>
class DynamicArray {
public:
    /// Creates an empty array. O(1).
    DynamicArray() {
        // TODO(Shivam, T-01): initialise the members you choose below (TRD §5.1).
    }

    /// Frees all storage. O(n).
    ~DynamicArray() {
        // TODO(Shivam, T-01): release the buffer (no leaks, AC-12).
    }

    /// Deep copy: the copy owns its own buffer. O(n).
    DynamicArray(const DynamicArray& other) {
        // TODO(Shivam, T-01): allocate a new buffer and copy every element (rule of three, 04_Implementation).
        (void)other;
    }

    /// Deep copy assignment; safe for self-assignment. O(n).
    DynamicArray& operator=(const DynamicArray& other) {
        // TODO(Shivam, T-01): handle a = a, free the old buffer, deep-copy other.
        (void)other;
        return *this;
    }

    /// Appends x; doubles capacity when full. Amortised O(1).
    void push_back(const T& x) {
        // TODO(Shivam, T-01): grow by doubling when size == capacity, then store x at the end.
        (void)x;
    }

    /// Removes the last element (precondition: !empty()). O(1).
    void pop_back() {
        // TODO(Shivam, T-01): shrink size by one; assert(!empty()) in Debug.
    }

    /// Element i (precondition: i < size()). O(1).
    T& operator[](std::size_t i) {
        // TODO(Shivam, T-01): return the stored element; assert(i < size). Remove the placeholder.
        (void)i;
        static T placeholder{};
        return placeholder;
    }

    /// Element i, read-only (precondition: i < size()). O(1).
    const T& operator[](std::size_t i) const {
        // TODO(Shivam, T-01): same as the non-const version. Remove the placeholder.
        (void)i;
        static const T placeholder{};
        return placeholder;
    }

    /// Last element (precondition: !empty()). O(1).
    T& back() {
        // TODO(Shivam, T-01): return the last element. Remove the placeholder.
        static T placeholder{};
        return placeholder;
    }

    /// Number of stored elements. O(1).
    std::size_t size() const {
        // TODO(Shivam, T-01): return the element count.
        return 0;
    }

    /// True when size() == 0. O(1).
    bool empty() const {
        // TODO(Shivam, T-01): implement using size().
        return true;
    }

    /// Removes all elements (document whether capacity is kept). O(n).
    void clear() {
        // TODO(Shivam, T-01): reset the array to empty.
    }

private:
    // TODO(Shivam, T-01): your members, e.g. a T* buffer, a size and a capacity.
};
