#pragma once
// NodePool — arena that owns every AVLNode ever created (D-03, TRD §7).
// Owner: Hamza (T-04). Contract: TRD §5.2.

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

    /// Allocates a new immutable node; computes height and Merkle hash from l and r. Amortised O(1) + O(L) hashing.
    const AVLNode* make(const std::string& k, const std::string& v, bool deleted,
                        const AVLNode* l, const AVLNode* r, int bornIn);

    /// Total nodes allocated so far (STATS, benchmark). O(1).
    std::size_t allocated() const;

private:
    // TODO(Hamza, T-04): remember every node you make so the destructor can free it
    // (e.g. our DynamicArray<const AVLNode*>), plus a counter for allocated().
};
