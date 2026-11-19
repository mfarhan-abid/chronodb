#pragma once
// AVLNode — one immutable node of the persistent AVL tree.
// Owner: Hamza (T-04). Contract: TRD §5.2.
// Every member is const, so "never mutate a node" is a compile error, not a promise.
// Nodes are only created by NodePool::make and are never deleted by anyone else (D-03).

#include <cstdint>
#include <string>

struct AVLNode {                       // immutable after construction
    const std::string key, value;
    const bool        deleted;         // tombstone (D-04)
    const AVLNode* const left;
    const AVLNode* const right;
    const int         height;          // a leaf has height 1, nullptr has 0 (agree on this, uncertain)
    const int         bornIn;          // version that created this node (for TRACE/TREE)
    const std::uint64_t hash;          // Merkle hash of this subtree (D-12)
};
