#pragma once
// TreePrinter — TREE and TREE --compare (FR-15). Read-only (NFR-08).
// Owner: Hamza (T-16). Contract: TRD §5.9.

#include <cstddef>
#include <ostream>

#include "chronodb/AVLNode.h"
#include "chronodb/Ansi.h"

class TreePrinter {
public:
    /// Remembers the colour helper and the print cap (default 63 nodes). O(1).
    TreePrinter(const Ansi& ansi, std::size_t maxNodes = 63);

    /// Draws root sideways (right subtree above, left below) with key, height and balance factor. O(n), capped.
    void print(std::ostream& out, const AVLNode* root) const;

    /// Like print, but colours nodes green (not in other) or grey (shared with other) and counts them.
    /// O(n_root + n_other) expected, O(n_other) extra space (PointerSet).
    void printCompare(std::ostream& out, const AVLNode* root, const AVLNode* other,
                      std::size_t& newCount, std::size_t& sharedCount) const;

private:
    const Ansi& ansi;
    std::size_t maxNodes;
};
