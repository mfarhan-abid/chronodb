#include "chronodb/TreePrinter.h"

TreePrinter::TreePrinter(const Ansi& colours, std::size_t maxNodesToPrint) : ansi(colours), maxNodes(maxNodesToPrint) {}

void TreePrinter::print(std::ostream& out, const AVLNode* root) const {
    // TODO(Hamza, T-16): reverse in-order (right, node, left) with indentation by depth; "key (hN, bf B)";
    // "(empty tree)" for nullptr; keys over 20 chars shortened with "…"; stop after maxNodes with "… (n more)" (FR-15).
    (void)root; (void)maxNodes;
    out << ansi.grey("(TREE not implemented yet: T-16)") << '\n';
}

void TreePrinter::printCompare(std::ostream& out, const AVLNode* root, const AVLNode* other,
                               std::size_t& newCount, std::size_t& sharedCount) const {
    // TODO(Hamza, T-16): put every node pointer of other into a PointerSet, then print root colouring each node
    // green (new) or grey (shared) and count both (MENTOR_BRIEF 3.14).
    (void)root; (void)other;
    newCount = 0;
    sharedCount = 0;
    out << ansi.grey("(TREE --compare not implemented yet: T-16)") << '\n';
}
