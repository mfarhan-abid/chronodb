#include "chronodb/PersistentAVL.h"

// Persistent AVL tree with path copying.
// T-05: insert, get, height, balanceFactor (+ trace events). T-06: markDeleted (tombstones, D-04).
// T-07: range, prefix, liveCount.
//
// THE ONE RULE: an existing node is never modified (its fields are const). To "change" a tree we build new
// nodes along the path from the root to the change and point them at the untouched subtrees, which are shared
// with older versions. Every function returns a NEW root; the old root still describes the old version.
//
// Rotations follow the same rule: instead of re-wiring pointers in place (which would corrupt older versions that
// share those nodes), each rotation builds the 2 or 3 nodes of the rotated shape from scratch. The path copies
// that a rotation replaces become unreachable garbage; the NodePool frees them at exit (D-03).

namespace pavl {

namespace {

void emit(TraceSink* trace, TraceEvent::Kind kind, const std::string& key, int balance = 0, int nodesCreated = 0,
          int shared = 0) {
    if (trace != nullptr) trace->on(TraceEvent{kind, key, balance, nodesCreated, shared});
}

// Nodes reachable from n that were created in `version`. A node can only point to nodes that already existed when it
// was made, so the walk can stop at the first older node: O(new nodes), not O(n).
int countBornIn(const AVLNode* n, int version) {
    if (n == nullptr || n->bornIn != version) return 0;
    return 1 + countBornIn(n->left, version) + countBornIn(n->right, version);
}

// The DONE event: new reachable nodes, shared nodes, height of the new tree.
void emitDone(TraceSink* trace, const std::string& key, const AVLNode* newRoot, int version) {
    if (trace == nullptr) return;
    const int fresh = countBornIn(newRoot, version);
    const int total = newRoot != nullptr ? static_cast<int>(newRoot->size) : 0;
    emit(trace, TraceEvent::DONE, key, height(newRoot), fresh, total - fresh);
}

// A new node with n's key/value/deleted flag but new children. O(1) + hashing.
const AVLNode* copyWith(NodePool& pool, const AVLNode* n, const AVLNode* left, const AVLNode* right, int bornIn) {
    return pool.make(n->key, n->value, n->deleted, left, right, bornIn);
}

// Restores the AVL property at z (|balance| <= 1) after one insert below it. z is already a fresh copy.
// The four cases, drawn for the left side (RR and RL are the mirror images):
//
//   LL (z leans left, x leans left):          LR (z leans left, x leans right):
//
//          z               x                         z                 y
//         /               / \                       /                 / \       .
//        x       ->      a   z                     x        ->       x   z      .
//       / \                 /                       \               / \ / \     .
//      a   b               b                         y             .  b c  .    .
//                                                   / \                         .
//                                                  b   c                        .
//
// Single rotations build 2 new nodes, double rotations 3 (reported in the ROTATE_* trace event).
const AVLNode* rebalance(NodePool& pool, const AVLNode* z, int bornIn, TraceSink* trace) {
    const int bf = balanceFactor(z);
    if (bf >= -1 && bf <= 1) return z;
    emit(trace, TraceEvent::IMBALANCE, z->key, bf);

    if (bf > 1) {
        const AVLNode* x = z->left;
        if (balanceFactor(x) >= 0) {                                         // LL: single right rotation
            const AVLNode* newZ = copyWith(pool, z, x->right, z->right, bornIn);
            const AVLNode* root = copyWith(pool, x, x->left, newZ, bornIn);
            emit(trace, TraceEvent::ROTATE_LL, z->key, bf, 2);
            return root;
        }
        const AVLNode* y = x->right;                                         // LR: double rotation
        const AVLNode* newX = copyWith(pool, x, x->left, y->left, bornIn);
        const AVLNode* newZ = copyWith(pool, z, y->right, z->right, bornIn);
        const AVLNode* root = copyWith(pool, y, newX, newZ, bornIn);
        emit(trace, TraceEvent::ROTATE_LR, z->key, bf, 3);
        return root;
    }

    const AVLNode* x = z->right;
    if (balanceFactor(x) <= 0) {                                             // RR: single left rotation
        const AVLNode* newZ = copyWith(pool, z, z->left, x->left, bornIn);
        const AVLNode* root = copyWith(pool, x, newZ, x->right, bornIn);
        emit(trace, TraceEvent::ROTATE_RR, z->key, bf, 2);
        return root;
    }
    const AVLNode* y = x->left;                                              // RL: double rotation
    const AVLNode* newZ = copyWith(pool, z, z->left, y->left, bornIn);
    const AVLNode* newX = copyWith(pool, x, y->right, x->right, bornIn);
    const AVLNode* root = copyWith(pool, y, newZ, newX, bornIn);
    emit(trace, TraceEvent::ROTATE_RL, z->key, bf, 3);
    return root;
}

// Recursive path-copying insert. Returns the new root of this subtree. O(log n).
const AVLNode* insertRec(NodePool& pool, const AVLNode* n, const std::string& key, const std::string& val,
                         int bornIn, TraceSink* trace) {
    if (n == nullptr) {                                                      // empty spot: the new leaf
        emit(trace, TraceEvent::CREATE, key, 0, 1);
        return pool.make(key, val, false, nullptr, nullptr, bornIn);
    }
    emit(trace, TraceEvent::COMPARE, n->key);
    if (key < n->key) {
        emit(trace, TraceEvent::GO_LEFT, n->key);
        const AVLNode* newLeft = insertRec(pool, n->left, key, val, bornIn, trace);
        emit(trace, TraceEvent::COPY, n->key, 0, 1);
        return rebalance(pool, copyWith(pool, n, newLeft, n->right, bornIn), bornIn, trace);
    }
    if (n->key < key) {
        emit(trace, TraceEvent::GO_RIGHT, n->key);
        const AVLNode* newRight = insertRec(pool, n->right, key, val, bornIn, trace);
        emit(trace, TraceEvent::COPY, n->key, 0, 1);
        return rebalance(pool, copyWith(pool, n, n->left, newRight, bornIn), bornIn, trace);
    }
    // Same key: replace the value (this also revives a tombstone). The shape does not change, so no rebalance.
    emit(trace, TraceEvent::COPY, n->key, 0, 1);
    return pool.make(key, val, false, n->left, n->right, bornIn);
}

// Path-copies down to key (which must exist and be live) and replaces that node with a tombstone copy.
// The tree's shape does not change, so no rebalancing is needed. O(log n) new nodes.
const AVLNode* deleteRec(NodePool& pool, const AVLNode* n, const std::string& key, int bornIn, TraceSink* trace) {
    emit(trace, TraceEvent::COMPARE, n->key);
    if (key < n->key) {
        emit(trace, TraceEvent::GO_LEFT, n->key);
        const AVLNode* newLeft = deleteRec(pool, n->left, key, bornIn, trace);
        emit(trace, TraceEvent::COPY, n->key, 0, 1);
        return copyWith(pool, n, newLeft, n->right, bornIn);
    }
    if (n->key < key) {
        emit(trace, TraceEvent::GO_RIGHT, n->key);
        const AVLNode* newRight = deleteRec(pool, n->right, key, bornIn, trace);
        emit(trace, TraceEvent::COPY, n->key, 0, 1);
        return copyWith(pool, n, n->left, newRight, bornIn);
    }
    // Found: same children, deleted = true. The value is dropped (older versions still hold it in their own node).
    emit(trace, TraceEvent::TOMBSTONE, n->key, 0, 1);
    return pool.make(n->key, "", true, n->left, n->right, bornIn);
}

// In-order walk that skips whole subtrees outside [lo, hi]: go left only if keys smaller than n->key can still be
// >= lo, go right only if larger keys can still be <= hi. Visits O(log n + k) nodes (+ tombstones in the range).
void rangeRec(const AVLNode* n, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out) {
    if (n == nullptr) return;
    if (lo < n->key) rangeRec(n->left, lo, hi, out);
    if (!(n->key < lo) && !(hi < n->key) && !n->deleted) out.push_back(KeyValue{n->key, n->value});
    if (n->key < hi) rangeRec(n->right, lo, hi, out);
}

bool startsWith(const std::string& s, const std::string& p) {
    return s.compare(0, p.size(), p) == 0;
}

// Keys with a given prefix form one contiguous block in sorted order, starting at the prefix itself.
// Left subtree can hold matches only if n->key > prefix; right subtree only if n->key < prefix or n->key matches.
void prefixRec(const AVLNode* n, const std::string& p, DynamicArray<KeyValue>& out) {
    if (n == nullptr) return;
    const bool match = startsWith(n->key, p);
    if (p < n->key) prefixRec(n->left, p, out);
    if (match && !n->deleted) out.push_back(KeyValue{n->key, n->value});
    if (match || n->key < p) prefixRec(n->right, p, out);
}

}  // namespace

const AVLNode* insert(NodePool& pool, const AVLNode* root, const std::string& key, const std::string& val,
                      int bornIn, TraceSink* trace) {
    const AVLNode* newRoot = insertRec(pool, root, key, val, bornIn, trace);
    emitDone(trace, key, newRoot, bornIn);
    return newRoot;
}

const AVLNode* markDeleted(NodePool& pool, const AVLNode* root, const std::string& key, int bornIn,
                           bool& found, TraceSink* trace) {
    // Check first, so deleting a missing key allocates nothing and returns the same root (no new version, PRD §14).
    std::string ignored;
    found = get(root, key, ignored);
    if (!found) return root;
    const AVLNode* newRoot = deleteRec(pool, root, key, bornIn, trace);
    emitDone(trace, key, newRoot, bornIn);
    return newRoot;
}

bool get(const AVLNode* root, const std::string& key, std::string& out) {
    const AVLNode* n = root;
    while (n != nullptr) {                       // plain BST search by byte order (D-02); O(height) = O(log n)
        if (key < n->key) {
            n = n->left;
        } else if (n->key < key) {
            n = n->right;
        } else {
            if (n->deleted) return false;        // a tombstone means "absent in this version"
            out = n->value;
            return true;
        }
    }
    return false;
}

void range(const AVLNode* root, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out) {
    if (hi < lo) return;                                         // lo > hi: empty result, not an error (PRD §14)
    rangeRec(root, lo, hi, out);
}

void prefix(const AVLNode* root, const std::string& prefix, DynamicArray<KeyValue>& out) {
    prefixRec(root, prefix, out);
}

std::size_t liveCount(const AVLNode* root) {
    if (root == nullptr) return 0;
    return (root->deleted ? 0 : 1) + liveCount(root->left) + liveCount(root->right);
}

int height(const AVLNode* n) {
    return n == nullptr ? 0 : n->height;
}

int balanceFactor(const AVLNode* n) {
    return n == nullptr ? 0 : height(n->left) - height(n->right);
}

}  // namespace pavl
