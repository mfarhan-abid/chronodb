// Unit tests for DynamicArray<T> — task T-01. 05_Testing §2 (basics row).
#include <string>

#include "TestFramework.h"
#include "chronodb/DynamicArray.h"

TEST(push_back_then_index) {
    DynamicArray<std::string> a;
    a.push_back("x");
    a.push_back("y");
    CHECK_EQ(a.size(), 2u);
    CHECK_EQ(a[0], std::string("x"));
    CHECK_EQ(a.back(), std::string("y"));
}

TEST(empty_array) {
    DynamicArray<int> a;
    CHECK(a.empty());
    CHECK_EQ(a.size(), 0u);
    CHECK_EQ(a.capacity(), 0u);          // lazy: no memory until the first push
}

TEST(one_element) {
    DynamicArray<int> a;
    a.push_back(42);
    CHECK(!a.empty());
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(a[0], 42);
    CHECK_EQ(a.back(), 42);
}

TEST(million_push_backs) {
    DynamicArray<int> a;
    const int n = 1000000;
    for (int i = 0; i < n; ++i) a.push_back(i);
    CHECK_EQ(a.size(), static_cast<std::size_t>(n));
    bool allRight = true;
    for (int i = 0; i < n; ++i) {
        if (a[static_cast<std::size_t>(i)] != i) allRight = false;
    }
    CHECK(allRight);
    // Doubling: capacity is at least the size and less than twice the size.
    CHECK(a.capacity() >= a.size());
    CHECK(a.capacity() < 2 * a.size());
}

TEST(growth_doubles) {
    DynamicArray<int> a;
    a.push_back(1);
    CHECK_EQ(a.capacity(), 4u);
    for (int i = 0; i < 4; ++i) a.push_back(i);    // 5 elements
    CHECK_EQ(a.capacity(), 8u);
}

TEST(pop_back_then_size) {
    DynamicArray<std::string> a;
    a.push_back("a");
    a.push_back("b");
    a.pop_back();
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(a.back(), std::string("a"));
    a.pop_back();
    CHECK(a.empty());
}

TEST(copy_then_modify_copy) {
    DynamicArray<std::string> a;
    a.push_back("one");
    a.push_back("two");
    DynamicArray<std::string> b(a);                // deep copy
    b[0] = "changed";
    b.push_back("three");
    CHECK_EQ(a.size(), 2u);
    CHECK_EQ(a[0], std::string("one"));            // the original is untouched
    CHECK_EQ(b.size(), 3u);
    CHECK_EQ(b[0], std::string("changed"));
}

TEST(copy_of_empty) {
    DynamicArray<int> a;
    DynamicArray<int> b(a);
    CHECK(b.empty());
    b.push_back(1);
    CHECK_EQ(b.size(), 1u);
}

TEST(assignment_replaces_contents) {
    DynamicArray<int> a, b;
    a.push_back(1);
    a.push_back(2);
    b.push_back(9);
    b = a;
    a[0] = 100;                                    // must not affect b
    CHECK_EQ(b.size(), 2u);
    CHECK_EQ(b[0], 1);
    CHECK_EQ(b[1], 2);
}

TEST(self_assignment_is_safe) {
    DynamicArray<std::string> a;
    a.push_back("keep");
    a.push_back("me");
    DynamicArray<std::string>& alias = a;
    a = alias;                                     // a = a, written through a reference
    CHECK_EQ(a.size(), 2u);
    CHECK_EQ(a[0], std::string("keep"));
    CHECK_EQ(a[1], std::string("me"));
}

TEST(clear_then_reuse) {
    DynamicArray<int> a;
    for (int i = 0; i < 10; ++i) a.push_back(i);
    const std::size_t capBefore = a.capacity();
    a.clear();
    CHECK(a.empty());
    CHECK_EQ(a.capacity(), capBefore);             // capacity kept
    a.push_back(7);
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(a[0], 7);
}

TEST(self_push_back_during_growth) {
    // a.push_back(a[0]) when the array is full: grow() frees the block a[0] lives in.
    DynamicArray<std::string> a;
    for (int i = 0; i < 4; ++i) a.push_back("a long string that does not fit in SSO #" + std::to_string(i));
    CHECK_EQ(a.size(), a.capacity());              // full, so the next push grows
    a.push_back(a[0]);
    CHECK_EQ(a.size(), 5u);
    CHECK_EQ(a[4], a[0]);
}
