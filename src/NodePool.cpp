#include "chronodb/NodePool.h"

NodePool::NodePool() {
    // TODO(Hamza, T-03): initialise your node list and counter (TRD §5.2).
}

NodePool::~NodePool() {
    // TODO(Hamza, T-03): delete every node this pool ever made (D-03 arena, TRD §7). Leak check: AC-12.
}

const AVLNode* NodePool::make(const std::string& k, const std::string& v, bool deleted,
                              const AVLNode* l, const AVLNode* r) {
    // TODO(Hamza, T-03): allocate a new AVLNode with height = 1 + max(height(l), height(r)),
    // remember it for the destructor, count it (TRD §5.2). Remove the placeholder.
    (void)k; (void)v; (void)deleted; (void)l; (void)r;
    return nullptr;
}

std::size_t NodePool::allocated() const {
    // TODO(Hamza, T-03): return how many nodes make() has created.
    return 0;
}
