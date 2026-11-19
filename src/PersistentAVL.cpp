#include "chronodb/PersistentAVL.h"

namespace pavl {

const AVLNode* insert(NodePool& pool, const AVLNode* root, const std::string& key, const std::string& val) {
    // TODO(Hamza, T-04): recursive path-copying insert: return NEW nodes on the way up, rebalance with
    // LL/RR/LR/RL rotations that build new nodes; never modify an existing node (TRD §5.3, MENTOR_BRIEF 3.3).
    (void)pool; (void)key; (void)val;
    return root;
}

const AVLNode* markDeleted(NodePool& pool, const AVLNode* root, const std::string& key, bool& found) {
    // TODO(Hamza, T-05): path-copy down to key and replace it with a tombstone copy; found = false if
    // absent or already deleted, then return root unchanged (D-04 Plan A, TRD §5.3).
    (void)pool; (void)key;
    found = false;
    return root;
}

const AVLNode* removeReal(NodePool& pool, const AVLNode* root, const std::string& key, bool& found) {
    // TODO(Hamza, T-15, stretch): real persistent delete incl. two-children case via in-order successor,
    // with path copying and rebalancing (D-04 Plan B).
    (void)pool; (void)key;
    found = false;
    return root;
}

bool get(const AVLNode* root, const std::string& key, std::string& out) {
    // TODO(Hamza, T-04): BST search by byte order (D-02); false for absent or tombstone (TRD §5.3).
    (void)root; (void)key; (void)out;
    return false;
}

void range(const AVLNode* root, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out) {
    // TODO(Hamza, T-06): in-order traversal with pruning on both sides; skip tombstones; nothing if lo > hi
    // (FR-05, TRD §6: O(log n + k)).
    (void)root; (void)lo; (void)hi; (void)out;
}

int height(const AVLNode* n) {
    // TODO(Hamza, T-04): 0 for nullptr, otherwise the stored height.
    (void)n;
    return 0;
}

int balanceFactor(const AVLNode* n) {
    // TODO(Hamza, T-04): height(left) - height(right); 0 for nullptr.
    (void)n;
    return 0;
}

}  // namespace pavl
