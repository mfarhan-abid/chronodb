#pragma once
// NodePool — arena that owns every AVLNode ever created (D-03, TRD §7).
// Owner: Hamza (T-03). Contract: TRD §5.2.

#include <cstddef>
#include <string>

#include "chronodb/AVLNode.h"

class NodePool {
public:
    /// Creates an empty pool. O(1).
    NodePool();

    /// Deletes every node this pool ever made. O(N), N = nodes allocated.
    ~NodePool();

    NodePool(const NodePool&) = delete;             // non-copyable: two pools must never free the same node
    NodePool& operator=(const NodePool&) = delete;

    /// Allocates a new immutable node and computes its height from l and r. Amortised O(1).
    const AVLNode* make(const std::string& k, const std::string& v, bool deleted,
                        const AVLNode* l, const AVLNode* r);

    /// Total nodes allocated so far (for STATS and the benchmark). O(1).
    std::size_t allocated() const;

private:
    // TODO(Hamza, T-03): remember every node you make so the destructor can free it
    // (e.g. our DynamicArray<const AVLNode*>), plus a counter for allocated().
};
