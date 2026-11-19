#pragma once
// Stack<T> — our own LIFO stack (transactions, the Diff walk, undo/redo).
// Owner: Farhan (T-02). Contract: TRD §5.1. Header-only because it is a template.

#include <cstddef>

template <typename T>
class Stack {
public:
    /// Pushes x on top. Amortised O(1).
    void push(const T& x) {
        // TODO(Farhan, T-02): store x on top (your choice: a DynamicArray<T> or linked nodes; TRD §5.1).
        (void)x;
    }

    /// Removes the top element (precondition: !empty()). O(1).
    void pop() {
        // TODO(Farhan, T-02): remove the top; guard the empty case with assert.
    }

    /// The top element (precondition: !empty()). O(1).
    T& top() {
        // TODO(Farhan, T-02): return the top element; assert(!empty()). Remove the placeholder.
        static T placeholder{};
        return placeholder;
    }

    /// The top element, read-only (precondition: !empty()). O(1).
    const T& top() const {
        // TODO(Farhan, T-02): same as the non-const version. Remove the placeholder.
        static const T placeholder{};
        return placeholder;
    }

    /// True when the stack has no elements. O(1).
    bool empty() const {
        // TODO(Farhan, T-02): implement.
        return true;
    }

    /// Number of elements. O(1).
    std::size_t size() const {
        // TODO(Farhan, T-02): implement.
        return 0;
    }

    /// Removes every element. O(n).
    void clear() {
        // TODO(Farhan, T-02): implement (UndoRedo clears the redo stack with this).
    }

private:
    // TODO(Farhan, T-02): your members. If you own raw memory, follow the rule of three (04_Implementation).
};
