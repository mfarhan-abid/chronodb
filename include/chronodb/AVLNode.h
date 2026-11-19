#pragma once
// AVLNode — one immutable node of the persistent AVL tree.
// Owner: Hamza (T-03). Contract: TRD §5.2.
// Every member is const, so "never mutate a node" is a compile error, not a promise.
// Nodes are only created by NodePool::make and are never deleted by anyone else (D-03).

#include <string>

struct AVLNode {                     // immutable after construction
    const std::string key;
    const std::string value;
    const bool        deleted;       // tombstone flag (D-04 Plan A)
    const AVLNode* const left;
    const AVLNode* const right;
    const int         height;        // height of this subtree; a leaf has height 1 (agree on this, uncertain)
};
