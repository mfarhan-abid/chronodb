#pragma once
// Tiny self-written test framework (no third-party libraries, NFR-04).
//
//   TEST(name) { ... }        registers a test (name must be a valid identifier, unique per file)
//   CHECK(cond)               fails the test (and keeps going) if cond is false
//   CHECK_EQ(actual, expected) fails if actual != expected, printing both values and file:line
//   SKIP("reason")            marks the test skipped and returns from it
//
// Compare like types in CHECK_EQ (e.g. arr.size() with 3u, not 3) to avoid sign-compare warnings.
// Run all tests:          ./build/chronodb_tests
// Run only matching ones: ./build/chronodb_tests avl      (substring of the test name)

#include <exception>
#include <iostream>
#include <sstream>
#include <string>

namespace tf {

using TestFn = void (*)();

struct TestCase {
    const char* name;
    const char* file;
    int line;
    TestFn fn;
    TestCase* next;
};

// Intrusive linked list of all registered tests (no std containers needed).
inline TestCase*& firstTest() { static TestCase* p = nullptr; return p; }
inline TestCase*& lastTest()  { static TestCase* p = nullptr; return p; }

struct Registrar {
    TestCase tc;
    Registrar(const char* name, const char* file, int line, TestFn fn) : tc{name, file, line, fn, nullptr} {
        if (firstTest() == nullptr) firstTest() = &tc;
        else lastTest()->next = &tc;
        lastTest() = &tc;
    }
};

struct State {
    int failures = 0;
    bool skipped = false;
    std::string skipReason;
};
inline State& state() { static State s; return s; }

inline void fail(const char* file, int line, const std::string& msg) {
    std::cout << "    " << file << ":" << line << ": " << msg << '\n';
    ++state().failures;
}

inline void skip(const char* reason) {
    state().skipped = true;
    state().skipReason = reason;
}

template <typename A, typename B>
void checkEq(const A& actual, const B& expected, const char* actualExpr, const char* expectedExpr,
             const char* file, int line) {
    if (!(actual == expected)) {
        std::ostringstream os;
        os << "CHECK_EQ(" << actualExpr << ", " << expectedExpr << ") failed: got [" << actual
           << "], expected [" << expected << "]";
        fail(file, line, os.str());
    }
}

inline bool contains(const char* text, const char* pattern) {
    return std::string(text).find(pattern) != std::string::npos;
}

// Runs every registered test (or only those whose name contains argv[1]).
// Prints one line per test and a summary. Returns 1 if any test failed, else 0.
inline int runAll(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int passed = 0, failed = 0, skipped = 0;
    for (TestCase* t = firstTest(); t != nullptr; t = t->next) {
        if (filter != nullptr && !contains(t->name, filter)) continue;
        state() = State{};
        try {
            t->fn();
        } catch (const std::exception& e) {
            fail(t->file, t->line, std::string("uncaught exception: ") + e.what());
        } catch (...) {
            fail(t->file, t->line, "uncaught non-standard exception");
        }
        if (state().failures > 0) {
            ++failed;
            std::cout << "[FAIL] " << t->name << '\n';
        } else if (state().skipped) {
            ++skipped;
            std::cout << "[SKIP] " << t->name << " (" << state().skipReason << ")\n";
        } else {
            ++passed;
            std::cout << "[PASS] " << t->name << '\n';
        }
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed, " << skipped << " skipped\n";
    return failed > 0 ? 1 : 0;
}

}  // namespace tf

#define TF_CONCAT_INNER(a, b) a##b
#define TF_CONCAT(a, b) TF_CONCAT_INNER(a, b)

#define TEST(name)                                                                              \
    static void TF_CONCAT(tf_test_, name)();                                                    \
    static ::tf::Registrar TF_CONCAT(tf_registrar_, name)(#name, __FILE__, __LINE__,            \
                                                           &TF_CONCAT(tf_test_, name));         \
    static void TF_CONCAT(tf_test_, name)()

#define CHECK(cond)                                                                             \
    do {                                                                                        \
        if (!(cond)) ::tf::fail(__FILE__, __LINE__, "CHECK(" #cond ") failed");                 \
    } while (0)

#define CHECK_EQ(actual, expected) ::tf::checkEq((actual), (expected), #actual, #expected, __FILE__, __LINE__)

#define SKIP(reason)                                                                            \
    do {                                                                                        \
        ::tf::skip(reason);                                                                     \
        return;                                                                                 \
    } while (0)
