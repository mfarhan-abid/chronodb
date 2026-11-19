#include "chronodb/TreePrinter.h"

#include <string>

#include "chronodb/PersistentAVL.h"
#include "chronodb/PointerSet.h"

// Task T-16 (FR-15, MENTOR_BRIEF 3.14). Read-only.
//
// Sideways drawing = REVERSE in-order (right subtree, node, left subtree), indented by depth, so the tree reads
// like a normal top-down tree turned 90 degrees anticlockwise (root on the left, the right subtree above).
//
//          /-- 7 (h1, bf 0)                 (COLOR OFF uses ASCII; COLOR ON uses box characters ┌── └── │)
//      /-- 6 (h2, bf 0)
//      |   \-- 5 (h1, bf 0)
//  4 (h3, bf 0)
//      ...
//
// Size cap: a tree with more than maxNodes nodes is cut to its top levels (depth < D where 2^D - 1 <= maxNodes,
// i.e. 6 levels for 63) and a "... (n more nodes)" note says how much was hidden.
// --compare: every node of the OTHER version goes into a PointerSet; then each node of this version is new (green)
// or shared (grey). Because nodes are immutable, a shared node's whole subtree is shared, so counting stops there.

namespace {

enum class Side { ROOT, RIGHT, LEFT };

struct Style {
    const Ansi& ansi;
    const PointerSet* other;       // nullptr = plain TREE
};

std::string shorten(const std::string& key, const Ansi& ansi) {
    if (key.size() <= 20) return key;
    return key.substr(0, 20) + (ansi.on() ? "…" : "...");
}

std::string label(const AVLNode* n, const Style& st) {
    std::string text = shorten(n->key, st.ansi);
    if (n->deleted) text += " [deleted]";
    text += " (h" + std::to_string(n->height) + ", bf " + std::to_string(pavl::balanceFactor(n)) + ")";
    if (st.other == nullptr) return n->deleted ? st.ansi.red(text) : text;
    if (st.other->contains(n)) return st.ansi.grey(text);
    return st.ansi.on() ? st.ansi.green(text) : text + " NEW";
}

void draw(std::ostream& out, const AVLNode* n, const std::string& indent, Side side, int depth, int maxDepth,
          const Style& st, std::size_t& printed) {
    if (n == nullptr || depth >= maxDepth) return;
    const bool on = st.ansi.on();
    const std::string bar = on ? "│   " : "|   ";
    const std::string space = "    ";
    const std::string& childIndent = indent;
    // A child keeps a vertical bar under it when its parent's line continues on that side.
    draw(out, n->right, childIndent + (side == Side::LEFT ? bar : space), Side::RIGHT, depth + 1, maxDepth, st, printed);
    std::string connector;
    if (side == Side::RIGHT) connector = on ? "┌── " : "/-- ";
    if (side == Side::LEFT) connector = on ? "└── " : "\\-- ";
    out << indent << connector << label(n, st) << '\n';
    ++printed;
    draw(out, n->left, childIndent + (side == Side::RIGHT ? bar : space), Side::LEFT, depth + 1, maxDepth, st, printed);
}

void drawTree(std::ostream& out, const AVLNode* root, std::size_t maxNodes, const Style& st) {
    if (root == nullptr) {
        out << "(empty tree)\n";
        return;
    }
    int maxDepth = 1 << 30;                                  // small trees: everything
    if (root->size > maxNodes) {
        maxDepth = 0;
        while ((static_cast<std::size_t>(1) << (maxDepth + 1)) - 1 <= maxNodes) ++maxDepth;
    }
    std::size_t printed = 0;
    draw(out, root, "", Side::ROOT, 0, maxDepth, st, printed);
    if (printed < root->size) {
        out << st.ansi.grey((st.ansi.on() ? "…" : "...") + std::string(" (") + std::to_string(root->size - printed) +
                            " more nodes below depth " + std::to_string(maxDepth) + ")")
            << '\n';
    }
}

void addAll(PointerSet& set, const AVLNode* n) {
    if (n == nullptr || !set.insert(n)) return;              // already in => its whole subtree is already in
    addAll(set, n->left);
    addAll(set, n->right);
}

void countNew(const AVLNode* n, const PointerSet& other, std::size_t& fresh, std::size_t& shared) {
    if (n == nullptr) return;
    if (other.contains(n)) {
        shared += n->size;                                   // immutable: the whole subtree is shared
        return;
    }
    ++fresh;
    countNew(n->left, other, fresh, shared);
    countNew(n->right, other, fresh, shared);
}

}  // namespace

TreePrinter::TreePrinter(const Ansi& colours, std::size_t maxNodesToPrint) : ansi(colours), maxNodes(maxNodesToPrint) {}

void TreePrinter::print(std::ostream& out, const AVLNode* root) const {
    drawTree(out, root, maxNodes, Style{ansi, nullptr});
}

void TreePrinter::printCompare(std::ostream& out, const AVLNode* root, const AVLNode* other,
                               std::size_t& newCount, std::size_t& sharedCount) const {
    PointerSet otherNodes;
    addAll(otherNodes, other);
    newCount = 0;
    sharedCount = 0;
    countNew(root, otherNodes, newCount, sharedCount);
    drawTree(out, root, maxNodes, Style{ansi, &otherNodes});
}
