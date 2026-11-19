// TRACE tests — task T-17. AC-16 (05_Testing §2). Golden text through CommandParser, COLOR OFF.
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Ansi.h"
#include "chronodb/ChronoDB.h"
#include "chronodb/CommandParser.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/Trace.h"

namespace {
class CountingSink : public TraceSink {
public:
    void on(const TraceEvent&) override { ++events; }
    int events = 0;
};

// Inserts the first two keys silently, then traces the third.
std::string traceThird(const char* a, const char* b, const char* c) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored;
    parser.execute(std::string("SET ") + a + " x", ignored);
    parser.execute(std::string("SET ") + b + " x", ignored);
    parser.execute("TRACE ON", ignored);
    std::ostringstream out;
    parser.execute(std::string("SET ") + c + " x", out);
    return out.str();
}
}  // namespace

TEST(node_count_same_trace_on_off) {
    NodePool withTrace, withoutTrace;
    CountingSink sink;
    const AVLNode* a = nullptr;
    const AVLNode* b = nullptr;
    for (int i = 1; i <= 3; ++i) {
        a = pavl::insert(withTrace, a, std::to_string(i), "x", i, &sink);
        b = pavl::insert(withoutTrace, b, std::to_string(i), "x", i);
    }
    CHECK_EQ(withTrace.allocated(), withoutTrace.allocated());
    CHECK(sink.events > 0);
}

TEST(rr_rotation_golden) {
    CHECK_EQ(traceThird("1", "2", "3"), std::string(
        "  -> at 1: go right\n"
        "  -> at 2: go right\n"
        "  -> create leaf 3 (new #1)\n"
        "  -> copy 2 (new #2)\n"
        "  -> copy 1 (new #3)\n"
        "  -> balance factor at 1 = -2\n"
        "  -> RR rotation at 1 (2 new nodes)\n"
        "OK 3 new nodes, 0 shared, height 2\n"
        "OK v3 created\n"));
}

TEST(lr_rotation_golden) {
    CHECK_EQ(traceThird("3", "1", "2"), std::string(
        "  -> at 3: go left\n"
        "  -> at 1: go right\n"
        "  -> create leaf 2 (new #1)\n"
        "  -> copy 1 (new #2)\n"
        "  -> copy 3 (new #3)\n"
        "  -> balance factor at 3 = +2\n"
        "  -> LR rotation at 3 (3 new nodes)\n"
        "OK 3 new nodes, 0 shared, height 2\n"
        "OK v3 created\n"));
}

TEST(trace_del_shows_tombstone) {
    ChronoDB db;
    Ansi ansi(false);
    CommandParser parser(db, ansi);
    std::ostringstream ignored, out;
    parser.execute("SET a 1", ignored);
    parser.execute("TRACE ON", ignored);
    parser.execute("DEL a", out);
    CHECK_EQ(out.str(), std::string("  -> tombstone a (new #1)\nOK 1 new nodes, 0 shared, height 1\nOK v2 created\n"));
}
