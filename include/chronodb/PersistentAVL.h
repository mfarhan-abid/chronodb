#pragma once
// PersistentAVL — pure functions over immutable AVLNode trees (path copying).
// Owner: Hamza (T-05, T-06, T-07). Contract: TRD §5.4.
// Rule: every function that "changes" a tree returns a NEW root. The old root and every node reachable
// from it are left unchanged. Rotations build new nodes. Nothing here owns memory or prints.

#include <cstddef>
#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/NodePool.h"
#include "chronodb/Trace.h"

/// One key/value pair returned by RANGE/KEYS (added at T-00: TRD §5.4 used it without defining it).
struct KeyValue {
    std::string key;
    std::string value;
};

namespace pavl {

/// Returns a new root with key = val (insert or update); reports steps to trace if not null. O(log n) time and new nodes.
const AVLNode* insert(NodePool& pool, const AVLNode* root, const std::string& key, const std::string& val,
                      int bornIn, TraceSink* trace = nullptr);

/// Returns a new root where key is a tombstone; found = false (root unchanged) if absent or already deleted. O(log n).
const AVLNode* markDeleted(NodePool& pool, const AVLNode* root, const std::string& key, int bornIn,
                           bool& found, TraceSink* trace = nullptr);

/// Looks up key; false if absent or a tombstone, otherwise out = value. O(log n).
bool get(const AVLNode* root, const std::string& key, std::string& out);

/// Appends live pairs with lo <= key <= hi in key order; nothing if lo > hi. O(log n + k).
void range(const AVLNode* root, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out);

/// Appends live pairs whose key starts with prefix, in key order (KEYS). O(log n + k).
void prefix(const AVLNode* root, const std::string& prefix, DynamicArray<KeyValue>& out);

/// Number of live (non-tombstone) keys. O(n); STATS keeps a running counter instead.
std::size_t liveCount(const AVLNode* root);

/// Height of n (0 for nullptr). O(1).
int height(const AVLNode* n);

/// height(left) - height(right) of n (0 for nullptr). O(1).
int balanceFactor(const AVLNode* n);

}  // namespace pavl
