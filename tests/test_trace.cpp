// TRACE tests — owner: Hamza (T-17). AC-16 (05_Testing §2).
#include "TestFramework.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/Trace.h"

namespace {
// A test-only sink that just counts events.
class CountingSink : public TraceSink {
public:
    void on(const TraceEvent&) override { ++events; }
    int events = 0;
};
}  // namespace

// Example test (pattern only) — NFR-08: TRACE never changes the number of nodes.
TEST(node_count_same_trace_on_off) {
    SKIP("enable when T-05 is done");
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

// TODO(Hamza, T-17): write these yourself (through CommandParser, COLOR OFF):
//   rr_rotation_golden (insert 1,2,3) / lr_rotation_golden (insert 3,1,2)
