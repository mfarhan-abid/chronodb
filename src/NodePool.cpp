#include "chronodb/NodePool.h"

NodePool::NodePool() {
    // TODO(Hamza, T-04): initialise your node list and counter (TRD §5.2).
}

NodePool::~NodePool() {
    // TODO(Hamza, T-04): delete every node this pool ever made (D-03 arena, TRD §7). Leak check: AC-12.
}

const AVLNode* NodePool::make(const std::string& k, const std::string& v, bool deleted,
                              const AVLNode* l, const AVLNode* r, int bornIn) {
    // TODO(Hamza, T-04): allocate a node with height = 1 + max(height(l), height(r)) and
    // hash = merkle::nodeHash(k, v, deleted, hash of l or 0, hash of r or 0); remember it; count it. Remove the placeholder.
    (void)k; (void)v; (void)deleted; (void)l; (void)r; (void)bornIn;
    return nullptr;
}

std::size_t NodePool::allocated() const {
    // TODO(Hamza, T-04): return how many nodes make() has created.
    return 0;
}
