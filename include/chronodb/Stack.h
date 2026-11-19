#pragma once
// Stack<T> — our own LIFO stack (transactions, the Diff walk, undo/redo).
// Task T-02. Contract: TRD §5.1. Header-only because it is a template.
//
// Design (decided at T-02): the stack is a thin layer over our DynamicArray<T>; the top is the LAST element.
//   - push = push_back, pop = pop_back, top = last element: all O(1) (push amortised O(1)).
//   - DynamicArray already follows the rule of three, so copying a Stack deep-copies it with no extra code.
//   - Alternative considered: linked nodes (one allocation per push, worse cache locality). The array wins.

#include <cassert>
#include <cstddef>

#include "chronodb/DynamicArray.h"

template <typename T>
class Stack {
public:
    /// Pushes x on top. Amortised O(1).
    void push(const T& x) { items.push_back(x); }

    /// Removes the top element (precondition: !empty()). O(1).
    void pop() {
        assert(!items.empty() && "pop on an empty Stack");
        items.pop_back();
    }

    /// The top element (precondition: !empty()). O(1).
    T& top() {
        assert(!items.empty() && "top on an empty Stack");
        return items.back();
    }

    /// The top element, read-only (precondition: !empty()). O(1).
    const T& top() const {
        assert(!items.empty() && "top on an empty Stack");
        return items[items.size() - 1];
    }

    /// True when the stack has no elements. O(1).
    bool empty() const { return items.empty(); }

    /// Number of elements. O(1).
    std::size_t size() const { return items.size(); }

    /// Removes every element (UndoRedo clears the redo stack with this). O(n).
    void clear() { items.clear(); }

private:
    DynamicArray<T> items;   // bottom at index 0, top at index size() - 1
};
