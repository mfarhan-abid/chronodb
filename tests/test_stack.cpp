// Unit tests for Stack<T> — owner: Farhan (T-02). 05_Testing §2 (basics row).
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
//   new_stack_is_empty / push_pop_until_empty / clear_empties / many_pushes (100,000) / stack_of_pointers
