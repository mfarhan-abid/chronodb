#include "chronodb/Diff.h"

void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out) {
    // TODO(Farhan, T-10): two in-order iterators driven by our Stack<const AVLNode*>, merged by key;
    // when both are about to descend into the SAME pointer, skip that subtree; tombstones = absent
    // (TRD §5.6). Count nodes visited in a test to back the complexity claim (O(n) worst case).
    (void)a; (void)b; (void)out;
}
