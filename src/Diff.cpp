#include "chronodb/Diff.h"

#include "chronodb/PersistentAVL.h"
#include "chronodb/Stack.h"

// Task T-10 (FR-06, TRD §5.7).
//
// IDEA: walk both trees in key order at the same time, like merging two sorted lists, and skip any subtree that
// both versions share (same pointer => same nodes => identical contents, thanks to immutability).
//
// Each side keeps an explicit Stack (our own) of "items" in in-order sequence; the top is what comes next:
//   - a WHOLE item = an entire subtree not yet looked into,
//   - a NODE item  = just that one node (its left part is already done, its right part is the item below it).
// Opening ("expanding") a WHOLE item pushes  WHOLE(right), NODE(n), WHOLE(left)  so the left part is on top.
//
// Loop: if both next items are the SAME whole subtree, pop both: that is the pointer skip. Otherwise open the larger
// whole subtree (more likely to contain the other side's next subtree), and when both tops are single nodes,
// compare keys exactly like a merge. Tombstones count as absent.
//
// HONEST COMPLEXITY: O(n) in the worst case (nothing shared, e.g. after a far rollback, or shapes that no longer
// line up); about O(d log n) when only d keys differ and subtrees are still shared. The stats prove which happened.
// (D-12 also allows skipping equal Merkle hashes with equal key ranges; we do pointer skips only, so
// skippedByHash stays 0. Recorded as a possible improvement.)

namespace {

struct Item {
    const AVLNode* node;
    bool whole;          // true = whole subtree, false = just this node
};

void dropEmpty(Stack<Item>& s) {
    while (!s.empty() && s.top().whole && s.top().node == nullptr) s.pop();
}

void expand(Stack<Item>& s, DiffStats& stats) {
    const AVLNode* n = s.top().node;
    s.pop();
    ++stats.visited;
    s.push(Item{n->right, true});
    s.push(Item{n, false});
    s.push(Item{n->left, true});
}

}  // namespace

void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out, DiffStats& stats) {
    stats = DiffStats{0, a ? a->size : 0, b ? b->size : 0, 0, 0};
    Stack<Item> sa, sb;
    sa.push(Item{a, true});
    sb.push(Item{b, true});

    while (true) {
        dropEmpty(sa);
        dropEmpty(sb);
        if (sa.empty() && sb.empty()) break;

        const bool aWhole = !sa.empty() && sa.top().whole;
        const bool bWhole = !sb.empty() && sb.top().whole;

        if (aWhole && bWhole && sa.top().node == sb.top().node) {     // shared subtree: skip it on both sides
            sa.pop();
            sb.pop();
            ++stats.skippedByPointer;
            continue;
        }
        if (aWhole && (!bWhole || pavl::height(sa.top().node) >= pavl::height(sb.top().node))) {
            expand(sa, stats);
            continue;
        }
        if (bWhole) {
            expand(sb, stats);
            continue;
        }

        // Both tops (where present) are single nodes: merge by key.
        const AVLNode* na = sa.empty() ? nullptr : sa.top().node;
        const AVLNode* nb = sb.empty() ? nullptr : sb.top().node;
        if (nb == nullptr || (na != nullptr && na->key < nb->key)) {              // key only in A
            if (!na->deleted) out.push_back(Change{Change::REMOVED, na->key, na->value, ""});
            sa.pop();
        } else if (na == nullptr || nb->key < na->key) {                          // key only in B
            if (!nb->deleted) out.push_back(Change{Change::ADDED, nb->key, "", nb->value});
            sb.pop();
        } else {                                                                  // same key in both
            if (!na->deleted && !nb->deleted) {
                if (na->value != nb->value) out.push_back(Change{Change::CHANGED, na->key, na->value, nb->value});
            } else if (!na->deleted) {
                out.push_back(Change{Change::REMOVED, na->key, na->value, ""});
            } else if (!nb->deleted) {
                out.push_back(Change{Change::ADDED, nb->key, "", nb->value});
            }
            sa.pop();
            sb.pop();
        }
    }
}
