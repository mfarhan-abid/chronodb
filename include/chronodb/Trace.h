#pragma once
// Trace events: the core reports its steps through an observer, so it never prints (D-16, TRD §5.3).
// Interface only. The CLI's sink (CommandParser::CliTrace) is owned by Hamza (T-17).

#include <string>

struct TraceEvent {
    enum Kind { COMPARE, GO_LEFT, GO_RIGHT, COPY, CREATE, IMBALANCE,
                ROTATE_LL, ROTATE_RR, ROTATE_LR, ROTATE_RL, TOMBSTONE, DONE } kind;
    std::string key;        // the node involved (for DONE: the key that was inserted/deleted)
    int balance;            // IMBALANCE/ROTATE_*: balance factor that broke; DONE: height of the new tree
    int nodesCreated;       // CREATE/COPY: 1; ROTATE_*: nodes the rotation built (2 or 3); DONE: total for the operation
};

class TraceSink {
public:
    virtual ~TraceSink() = default;
    /// Receives one event. Must never change the tree (NFR-08).
    virtual void on(const TraceEvent& event) = 0;
};
