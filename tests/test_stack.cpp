// Unit tests for Stack<T> — task T-02. 05_Testing §2 (basics row).
#include <string>

#include "TestFramework.h"
#include "chronodb/AVLNode.h"
#include "chronodb/Stack.h"

TEST(lifo_order) {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK_EQ(s.size(), 3u);
    CHECK_EQ(s.top(), 3);
    s.pop();
    CHECK_EQ(s.top(), 2);
}

TEST(new_stack_is_empty) {
    Stack<std::string> s;
    CHECK(s.empty());
    CHECK_EQ(s.size(), 0u);
}

TEST(push_pop_until_empty) {
    Stack<std::string> s;
    s.push("a");
    s.push("b");
    CHECK_EQ(s.top(), std::string("b"));
    s.pop();
    CHECK_EQ(s.top(), std::string("a"));
    s.pop();
    CHECK(s.empty());
    s.push("again");                         // reusable after becoming empty
    CHECK_EQ(s.top(), std::string("again"));
}

TEST(top_can_modify) {
    Stack<int> s;
    s.push(5);
    s.top() = 6;
    CHECK_EQ(s.top(), 6);
    const Stack<int>& view = s;
    CHECK_EQ(view.top(), 6);                 // const overload
}

TEST(clear_empties) {
    Stack<int> s;
    for (int i = 0; i < 10; ++i) s.push(i);
    s.clear();
    CHECK(s.empty());
    s.push(1);
    CHECK_EQ(s.size(), 1u);
}

TEST(many_pushes) {
    Stack<int> s;
    const int n = 100000;
    for (int i = 0; i < n; ++i) s.push(i);
    CHECK_EQ(s.size(), static_cast<std::size_t>(n));
    bool lifo = true;
    for (int i = n - 1; i >= 0; --i) {
        if (s.top() != i) lifo = false;
        s.pop();
    }
    CHECK(lifo);
    CHECK(s.empty());
}

TEST(stack_of_pointers) {
    // Diff walks trees with a Stack<const AVLNode*>; only pointer identity matters here.
    int a = 0, b = 0;
    Stack<const void*> s;
    s.push(&a);
    s.push(&b);
    CHECK(s.top() == &b);
    s.pop();
    CHECK(s.top() == &a);
    Stack<const AVLNode*> nodes;
    nodes.push(nullptr);
    CHECK(nodes.top() == nullptr);
}

TEST(copy_is_independent) {
    Stack<std::string> s;
    s.push("x");
    Stack<std::string> t(s);
    t.push("y");
    CHECK_EQ(s.size(), 1u);
    CHECK_EQ(t.size(), 2u);
    CHECK_EQ(s.top(), std::string("x"));
}
