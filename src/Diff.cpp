#include "chronodb/Diff.h"

void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out, DiffStats& stats) {
    // TODO(Farhan, T-10): two in-order iterators on our Stack<const AVLNode*>, merged by key; when both are about
    // to enter the same pointer (or, D-12, equal Merkle hash AND equal key range) skip that subtree; tombstones
    // = absent; count visited/skipped in stats (TRD §5.7). Worst case O(n): the stats line must show it.
    (void)a; (void)b; (void)out;
    stats = DiffStats{0, 0, 0, 0, 0};
}
