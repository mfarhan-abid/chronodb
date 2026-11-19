// Unit tests for Stack<T> — owner: Farhan (T-02). Plan: 03_Implementation_Plan T-02.
#include "TestFramework.h"
#include "chronodb/Stack.h"

// Example test (pattern only).
TEST(lifo_order) {
    SKIP("enable when T-02 is done");
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK_EQ(s.size(), 3u);
    CHECK_EQ(s.top(), 3);
    s.pop();
    CHECK_EQ(s.top(), 2);
}

// TODO(Farhan, T-02): write these yourself:
//   new_stack_is_empty
//   push_pop_until_empty
//   many_pushes                   (100,000 elements, still LIFO)
//   stack_of_pointers             (Stack<const AVLNode*> as used by Diff)
