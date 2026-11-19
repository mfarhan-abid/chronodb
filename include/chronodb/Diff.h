#pragma once
// Diff — keys added, removed and changed between two tree versions, with honest statistics.
// Owner: Farhan (T-10). Contract: TRD §5.7.

#include <cstddef>
#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

struct Change {
    enum Kind { ADDED, REMOVED, CHANGED } kind;
    std::string key, oldValue, newValue;
};

struct DiffStats {
    std::size_t visited, totalA, totalB, skippedByPointer, skippedByHash;
};

/// Appends the changes from a to b sorted by key and fills stats; tombstones count as absent.
/// O(n) worst case; about O(d log n) when d keys differ and subtrees are still shared (TRD §6).
void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out, DiffStats& stats);
