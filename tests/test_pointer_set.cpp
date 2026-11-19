// PointerSet tests — owner: Hamza (T-15). 05_Testing §2 (basics row).
#include "TestFramework.h"
#include "chronodb/PointerSet.h"

// Example test (pattern only).
TEST(insert_twice_returns_false) {
    SKIP("enable when T-15 is done");
    PointerSet s;
    int x = 0;
    CHECK(s.insert(&x));
    CHECK(!s.insert(&x));
    CHECK(s.contains(&x));
    CHECK_EQ(s.size(), 1u);
}

// TODO(Hamza, T-15): write these yourself:
//   million_pointers_with_resize / contains_absent_false / clear_empties
