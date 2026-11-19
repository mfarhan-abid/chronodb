// PointerSet tests — task T-15. 05_Testing §2 (basics row).
#include "TestFramework.h"
#include "chronodb/PointerSet.h"

TEST(insert_twice_returns_false) {
    PointerSet s;
    int x = 0;
    CHECK(s.insert(&x));
    CHECK(!s.insert(&x));
    CHECK(s.contains(&x));
    CHECK_EQ(s.size(), 1u);
}

TEST(million_pointers_with_resize) {
    // Addresses inside one big array: neighbours differ only in low bits, the case the mixing hash is for.
    const int n = 1000000;
    char* block = new char[n];
    PointerSet s;
    bool inserted = true;
    for (int i = 0; i < n; ++i) if (!s.insert(block + i)) inserted = false;
    CHECK(inserted);
    CHECK_EQ(s.size(), static_cast<std::size_t>(n));
    bool found = true;
    for (int i = 0; i < n; i += 997) if (!s.contains(block + i)) found = false;
    CHECK(found);
    CHECK(!s.contains(block + n));            // one past the end was never inserted
    delete[] block;
}

TEST(contains_absent_false_and_null) {
    PointerSet s;
    int a = 0, b = 0;
    s.insert(&a);
    CHECK(!s.contains(&b));
    CHECK(!s.insert(nullptr));
    CHECK(!s.contains(nullptr));
    CHECK_EQ(s.size(), 1u);
}

TEST(clear_empties) {
    PointerSet s;
    int a = 0;
    s.insert(&a);
    s.clear();
    CHECK_EQ(s.size(), 0u);
    CHECK(!s.contains(&a));
    CHECK(s.insert(&a));
}
