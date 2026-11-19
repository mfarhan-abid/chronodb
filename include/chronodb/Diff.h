#pragma once
// Diff — keys added, removed and changed between two tree versions.
// Owner: Farhan (T-10). Contract: TRD §5.6.

#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

struct Change {
    enum Kind { ADDED, REMOVED, CHANGED } kind;
    std::string key, oldValue, newValue;
};

/// Appends the changes from tree a to tree b, sorted by key; tombstones count as absent.
/// O(n) worst case; about O(d log n) when d keys changed and subtrees are still shared (TRD §6).
void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out);
