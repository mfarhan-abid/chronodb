#pragma once
// NodePool — arena that owns every AVLNode ever created (D-03, TRD §7).
// Task T-04. Contract: TRD §5.2.
//
// Why an arena: versions share nodes, so no node owns its children and no single version can free them.
// The pool records every node it makes and deletes all of them exactly once, in its destructor.

#include <cstddef>
#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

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
    DynamicArray<const AVLNode*> nodes;   // every node ever made, in creation order
};
