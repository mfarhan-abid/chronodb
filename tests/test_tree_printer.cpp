// TREE tests — task T-16. AC-15 (05_Testing §2). Golden text with COLOR OFF.
#include <random>
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/TreePrinter.h"

namespace {
class DoneCatcher : public TraceSink {
public:
    void on(const TraceEvent& e) override {
        if (e.kind == TraceEvent::DONE) { fresh = e.nodesCreated; shared = e.shared; }
    }
    int fresh = -1, shared = -1;
};

std::size_t countLines(const std::string& s) {
    std::size_t n = 0;
    for (char c : s) if (c == '\n') ++n;
    return n;
}
}  // namespace

TEST(empty_tree) {
    Ansi ansi(false);
    TreePrinter printer(ansi);
    std::ostringstream out;
    printer.print(out, nullptr);
    CHECK_EQ(out.str(), std::string("(empty tree)\n"));
}

TEST(golden_7_keys) {
    NodePool pool;
    const AVLNode* r = nullptr;
    const char* order[] = {"4", "2", "6", "1", "3", "5", "7"};
    int v = 1;
    for (const char* k : order) r = pavl::insert(pool, r, k, "x", v++);
    Ansi ansi(false);
    TreePrinter printer(ansi);
    std::ostringstream out;
    printer.print(out, r);
    CHECK_EQ(out.str(), std::string(
        "        /-- 7 (h1, bf 0)\n"
        "    /-- 6 (h2, bf 0)\n"
        "    |   \\-- 5 (h1, bf 0)\n"
        "4 (h3, bf 0)\n"
        "    |   /-- 3 (h1, bf 0)\n"
        "    \\-- 2 (h2, bf 0)\n"
        "        \\-- 1 (h1, bf 0)\n"));
}

TEST(compare_counts_match_trace) {
    std::mt19937 rng(5);
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 1; i <= 200; ++i) r = pavl::insert(pool, r, "k" + std::to_string(rng() % 1000), "v", i);
    bool allMatch = true;
    for (int i = 201; i <= 230; ++i) {
        DoneCatcher done;
        const AVLNode* next = pavl::insert(pool, r, "k" + std::to_string(rng() % 1000), "w", i, &done);
        Ansi ansi(false);
        TreePrinter printer(ansi);
        std::ostringstream out;
        std::size_t fresh = 0, shared = 0;
        printer.printCompare(out, next, r, fresh, shared);
        if (static_cast<int>(fresh) != done.fresh || static_cast<int>(shared) != done.shared) allMatch = false;
        if (fresh + shared != next->size) allMatch = false;
        r = next;
    }
    CHECK(allMatch);
}

TEST(rollback_compare_has_zero_new_nodes) {
    NodePool pool;
    const AVLNode* v1 = pavl::insert(pool, nullptr, "a", "1", 1);
    v1 = pavl::insert(pool, v1, "b", "1", 2);
    Ansi ansi(false);
    TreePrinter printer(ansi);
    std::ostringstream out;
    std::size_t fresh = 9, shared = 9;
    printer.printCompare(out, v1, v1, fresh, shared);      // a rollback reuses the root itself
    CHECK_EQ(fresh, 0u);
    CHECK_EQ(shared, 2u);
}

TEST(cap_63) {
    NodePool pool;
    const AVLNode* r = nullptr;
    for (int i = 0; i < 500; ++i) r = pavl::insert(pool, r, "k" + std::to_string(1000 + i), "v", i + 1);
    Ansi ansi(false);
    TreePrinter printer(ansi);
    std::ostringstream out;
    printer.print(out, r);
    const std::string text = out.str();
    CHECK(countLines(text) <= 64u);                         // 63 nodes + 1 note line
    CHECK(text.find("more nodes below depth 6") != std::string::npos);
}

TEST(long_key_shortened) {
    NodePool pool;
    const AVLNode* r = pavl::insert(pool, nullptr, std::string(10000, 'k'), "v", 1);
    Ansi ansi(false);
    TreePrinter printer(ansi);
    std::ostringstream out;
    printer.print(out, r);
    CHECK_EQ(out.str(), std::string(20, 'k') + "... (h1, bf 0)\n");
}
