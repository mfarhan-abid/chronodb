#include "chronodb/PersistentAVL.h"

namespace pavl {

const AVLNode* insert(NodePool& pool, const AVLNode* root, const std::string& key, const std::string& val,
                      int bornIn, TraceSink* trace) {
    // TODO(Hamza, T-05): recursive path-copying insert returning NEW nodes; rebalance with LL/RR/LR/RL rotations
    // that build new nodes; never modify an existing node; send COMPARE/COPY/CREATE/ROTATE_* events to trace
    // when it is not null (TRD §5.3–5.4, MENTOR_BRIEF 3.3, 3.13).
    (void)pool; (void)key; (void)val; (void)bornIn; (void)trace;
    return root;
}

const AVLNode* markDeleted(NodePool& pool, const AVLNode* root, const std::string& key, int bornIn,
                           bool& found, TraceSink* trace) {
    // TODO(Hamza, T-06): path-copy down to key and replace it with a tombstone copy; found = false and return
    // root unchanged if absent or already deleted (D-04).
    (void)pool; (void)key; (void)bornIn; (void)trace;
    found = false;
    return root;
}

bool get(const AVLNode* root, const std::string& key, std::string& out) {
    // TODO(Hamza, T-05): BST search by byte order (D-02); false for absent or tombstone.
    (void)root; (void)key; (void)out;
    return false;
}

void range(const AVLNode* root, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out) {
    // TODO(Hamza, T-07): in-order traversal with pruning on both sides; skip tombstones; nothing if lo > hi (FR-05).
    (void)root; (void)lo; (void)hi; (void)out;
}

void prefix(const AVLNode* root, const std::string& prefix, DynamicArray<KeyValue>& out) {
    // TODO(Hamza, T-07): like range, pruning subtrees that cannot start with prefix (FR-23).
    (void)root; (void)prefix; (void)out;
}

std::size_t liveCount(const AVLNode* root) {
    // TODO(Hamza, T-07): count non-tombstone nodes (used in tests; STATS keeps a counter instead).
    (void)root;
    return 0;
}

int height(const AVLNode* n) {
    // TODO(Hamza, T-05): 0 for nullptr, otherwise the stored height.
    (void)n;
    return 0;
}

int balanceFactor(const AVLNode* n) {
    // TODO(Hamza, T-05): height(left) - height(right); 0 for nullptr.
    (void)n;
    return 0;
}

}  // namespace pavl
