#pragma once
// HASHVIZ — draws the hash table's buckets and a histogram of chain lengths (FR-19). Read-only.
// Owner: Shivam (T-20). Contract: TRD §5.9.

#include <ostream>

#include "chronodb/Ansi.h"
#include "chronodb/HashTable.h"

/// One row per non-empty bucket with its chain, then a chain-length histogram; large tables show a summary
/// and the 10 longest chains. O(buckets + n).
void hashViz(std::ostream& out, const HashTable& table, const Ansi& ansi);
