// Unit tests for DynamicArray<T> — owner: Shivam (T-01). 05_Testing §2 (basics row).
#include <string>

#include "TestFramework.h"
#include "chronodb/DynamicArray.h"

// Example test (pattern only).
TEST(push_back_then_index) {
    SKIP("enable when T-01 is done");
    DynamicArray<std::string> a;
    a.push_back("x");
    a.push_back("y");
    CHECK_EQ(a.size(), 2u);
    CHECK_EQ(a[0], std::string("x"));
    CHECK_EQ(a.back(), std::string("y"));
}

// TODO(Shivam, T-01): write these yourself:
//   empty_array / one_element / million_push_backs (growth by doubling)
//   pop_back_then_size / copy_then_modify_copy (deep copy) / self_assignment_is_safe / clear_then_reuse
