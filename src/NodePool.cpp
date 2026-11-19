#include "chronodb/NodePool.h"

#include "chronodb/Merkle.h"

// Task T-04 (D-03).

NodePool::NodePool() = default;

NodePool::~NodePool() {
    // Each node is deleted exactly once: nodes never delete each other, only the pool does.
    for (std::size_t i = 0; i < nodes.size(); ++i) delete nodes[i];
}

const AVLNode* NodePool::make(const std::string& k, const std::string& v, bool deleted,
                              const AVLNode* l, const AVLNode* r, int bornIn) {
    const int lh = l ? l->height : 0;
    const int rh = r ? r->height : 0;
    const int height = 1 + (lh > rh ? lh : rh);                     // leaf = 1, empty = 0
    const std::uint64_t hash = merkle::nodeHash(k, v, deleted, l ? l->hash : 0, r ? r->hash : 0);

    // Reserve the slot first, so if growing the list fails, no node is left unowned.
    nodes.push_back(nullptr);
    const std::size_t size = 1 + (l ? l->size : 0) + (r ? r->size : 0);
    const AVLNode* node = new AVLNode{k, v, deleted, l, r, height, bornIn, hash, size};
    nodes.back() = node;
    return node;
}

std::size_t NodePool::allocated() const {
    return nodes.size();
}
