#pragma once
// PersistentAVL — pure functions over immutable AVLNode trees (path copying).
// Owner: Hamza (T-04, T-05, T-06, T-15). Contract: TRD §5.3.
// Rule: every function that "changes" a tree returns a NEW root. The old root and every
// node reachable from it are left unchanged. Rotations build new nodes. Nothing here owns memory.

#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/NodePool.h"

/// One key/value pair returned by range queries (added at T-00; TRD §5.3 used it without defining it).
struct KeyValue {
    std::string key;
    std::string value;
};

namespace pavl {

/// Returns a new root with key = val (insert or update). O(log n) time, O(log n) new nodes.
const AVLNode* insert(NodePool& pool, const AVLNode* root, const std::string& key, const std::string& val);

/// Returns a new root where key is a tombstone (Plan A); found = false if key is absent or already deleted. O(log n).
const AVLNode* markDeleted(NodePool& pool, const AVLNode* root, const std::string& key, bool& found);

/// (Stretch, Plan B) Returns a new root with key truly removed and the tree rebalanced. O(log n).
const AVLNode* removeReal(NodePool& pool, const AVLNode* root, const std::string& key, bool& found);

/// Looks up key; false if absent or a tombstone, otherwise out = value. O(log n).
bool get(const AVLNode* root, const std::string& key, std::string& out);

/// Appends live pairs with lo <= key <= hi in key order; nothing if lo > hi. O(log n + k).
void range(const AVLNode* root, const std::string& lo, const std::string& hi,
           DynamicArray<KeyValue>& out);

/// Height of n (0 for nullptr). O(1).
int height(const AVLNode* n);

/// height(left) - height(right) of n (0 for nullptr). O(1).
int balanceFactor(const AVLNode* n);

}  // namespace pavl
