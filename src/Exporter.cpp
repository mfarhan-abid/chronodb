#include "chronodb/Exporter.h"

#include <cstdint>
#include <fstream>
#include <sstream>

#include "chronodb/DynamicArray.h"
#include "chronodb/PointerSet.h"

// Task T-18 (FR-17, MENTOR_BRIEF 3.20). Read-only.
// Two versions drawn together form a DAG: a node shared by both versions has a parent in each, but it is drawn ONCE.
//   .dot  : Graphviz text. One line per unique node, one line per edge, two root lines. Graphviz does the layout.
//   .html : one self-contained page with inline SVG (no scripts, no internet). Our own simple layout:
//           x = position in key order over the union of both trees, y = depth (the smaller depth for shared nodes).
// Colours: grey = shared by both versions, green = only in vB (new), red = only in vA (replaced).

namespace exporter {

namespace {

const std::size_t HTML_NODE_LIMIT = 400;   // beyond this an SVG is unreadable; the .dot export has no limit

// Pointer -> slot number, with open addressing (same idea as PointerSet, but it also stores an index).
class NodeIndex {
public:
    explicit NodeIndex(std::size_t expected) : cap(16) {
        while (cap < expected * 2 + 2) cap *= 2;
        keys = new const AVLNode*[cap]();
        values = new std::size_t[cap]();
    }
    ~NodeIndex() { delete[] keys; delete[] values; }
    NodeIndex(const NodeIndex&) = delete;
    NodeIndex& operator=(const NodeIndex&) = delete;

    void put(const AVLNode* n, std::size_t value) {
        std::size_t i = slot(n);
        while (keys[i] != nullptr && keys[i] != n) i = (i + 1) & (cap - 1);
        keys[i] = n;
        values[i] = value;
    }
    bool get(const AVLNode* n, std::size_t& value) const {
        std::size_t i = slot(n);
        while (keys[i] != nullptr) {
            if (keys[i] == n) { value = values[i]; return true; }
            i = (i + 1) & (cap - 1);
        }
        return false;
    }

private:
    std::size_t slot(const AVLNode* n) const {
        std::uint64_t x = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(n));
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33;
        return static_cast<std::size_t>(x) & (cap - 1);
    }
    std::size_t cap;
    const AVLNode** keys;
    std::size_t* values;
};

struct Placed {
    const AVLNode* node;
    int depth;
};

// In-order list of every node of a tree (including tombstones), with depths. O(n).
void inOrder(const AVLNode* n, int depth, DynamicArray<Placed>& out) {
    if (n == nullptr) return;
    inOrder(n->left, depth + 1, out);
    out.push_back(Placed{n, depth});
    inOrder(n->right, depth + 1, out);
}

// Union of both trees in key order, each node once (merge of two sorted lists, like Diff). O(n_A + n_B).
void unionInOrder(const AVLNode* a, const AVLNode* b, DynamicArray<Placed>& out) {
    DynamicArray<Placed> la, lb;
    inOrder(a, 0, la);
    inOrder(b, 0, lb);
    std::size_t i = 0, j = 0;
    while (i < la.size() || j < lb.size()) {
        if (j == lb.size() || (i < la.size() && la[i].node->key < lb[j].node->key)) {
            out.push_back(la[i++]);
        } else if (i == la.size() || lb[j].node->key < la[i].node->key) {
            out.push_back(lb[j++]);
        } else if (la[i].node == lb[j].node) {                       // the same shared node: draw once
            Placed p = la[i];
            if (lb[j].depth < p.depth) p.depth = lb[j].depth;
            out.push_back(p);
            ++i;
            ++j;
        } else {                                                     // same key, different nodes: both
            out.push_back(la[i++]);
            out.push_back(lb[j++]);
        }
    }
}

void addAll(PointerSet& set, const AVLNode* n) {
    if (n == nullptr || !set.insert(n)) return;
    addAll(set, n->left);
    addAll(set, n->right);
}

std::string shorten(const std::string& key, std::size_t max) {
    return key.size() <= max ? key : key.substr(0, max) + "...";
}

std::string escapeDot(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        r += c;
    }
    return r;
}

std::string escapeHtml(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '&') r += "&amp;";
        else if (c == '<') r += "&lt;";
        else if (c == '>') r += "&gt;";
        else if (c == '"') r += "&quot;";
        else r += c;
    }
    return r;
}

std::string idOf(const AVLNode* n) {
    std::ostringstream os;
    os << 'n' << static_cast<const void*>(n);
    return os.str();
}

// "shared", "new" (only in B) or "old" (only in A).
const char* kindOf(const AVLNode* n, const PointerSet& inA, const PointerSet& inB, bool twoVersions) {
    if (!twoVersions) return "shared";
    const bool a = inA.contains(n), b = inB.contains(n);
    if (a && b) return "shared";
    return b ? "new" : "old";
}

}  // namespace

bool toDot(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb) {
    std::ofstream out(path);
    if (!out) return false;
    const bool two = vb >= 0;
    PointerSet inA, inB;
    addAll(inA, a);
    addAll(inB, b);
    DynamicArray<Placed> nodes;
    unionInOrder(a, b, nodes);

    out << "digraph ChronoDB {\n"
        << "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\"];\n";
    out << "  root_a [label=\"v" << va << "\", shape=plaintext, style=\"\"];\n";
    if (two) out << "  root_b [label=\"v" << vb << "\", shape=plaintext, style=\"\"];\n";
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const AVLNode* n = nodes[i].node;
        const std::string kind = kindOf(n, inA, inB, two);
        const char* fill = kind == "shared" ? "#d9d9d9" : (kind == "new" ? "#a7e3a1" : "#f4b6b6");
        out << "  " << idOf(n) << " [label=\"" << escapeDot(shorten(n->key, 20))
            << (n->deleted ? "\\n[deleted]" : "\\n" + escapeDot(shorten(n->value, 20))) << "\", fillcolor=\"" << fill
            << "\"];\n";
    }
    if (a != nullptr) out << "  root_a -> " << idOf(a) << ";\n";
    if (two && b != nullptr) out << "  root_b -> " << idOf(b) << ";\n";
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const AVLNode* n = nodes[i].node;
        if (n->left != nullptr) out << "  " << idOf(n) << " -> " << idOf(n->left) << " [label=\"L\"];\n";
        if (n->right != nullptr) out << "  " << idOf(n) << " -> " << idOf(n->right) << " [label=\"R\"];\n";
    }
    out << "}\n";
    return static_cast<bool>(out);
}

bool toHtml(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb) {
    const bool two = vb >= 0;
    PointerSet inA, inB;
    addAll(inA, a);
    addAll(inB, b);
    DynamicArray<Placed> nodes;
    unionInOrder(a, b, nodes);
    if (nodes.size() > HTML_NODE_LIMIT) return false;   // too big to draw readably; use .dot

    std::ofstream out(path);
    if (!out) return false;

    const int dx = 70, dy = 80, margin = 50, boxW = 62, boxH = 34;
    int maxDepth = 0;
    NodeIndex index(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        index.put(nodes[i].node, i);
        if (nodes[i].depth > maxDepth) maxDepth = nodes[i].depth;
    }
    const int width = margin * 2 + static_cast<int>(nodes.size()) * dx;
    const int height = margin * 2 + 40 + (maxDepth + 1) * dy;
    auto x = [&](std::size_t i) { return margin + static_cast<int>(i) * dx + dx / 2; };
    auto y = [&](std::size_t i) { return margin + 40 + nodes[i].depth * dy; };

    out << "<!doctype html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">\n"
        << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        << "<title>ChronoDB v" << va << (two ? " vs v" + std::to_string(vb) : std::string()) << "</title>\n"
        << "<style>body{font-family:Helvetica,Arial,sans-serif;margin:16px;background:#fff;color:#222}"
        << ".legend span{display:inline-block;padding:2px 8px;margin-right:8px;border-radius:4px}"
        << "svg{border:1px solid #ddd;max-width:100%;height:auto}</style></head><body>\n"
        << "<h1>ChronoDB: v" << va << (two ? " and v" + std::to_string(vb) + " share memory" : std::string()) << "</h1>\n"
        << "<p class=\"legend\"><span style=\"background:#d9d9d9\">shared node (stored once)</span>";
    if (two) {
        out << "<span style=\"background:#a7e3a1\">only in v" << vb << " (new)</span>"
            << "<span style=\"background:#f4b6b6\">only in v" << va << " (replaced)</span>";
    }
    out << "</p>\n<p>" << nodes.size() << " nodes drawn for " << (a ? a->size : 0) << (two ? " + " + std::to_string(b ? b->size : 0) : std::string())
        << " nodes in the version(s): every grey box is memory the versions share.</p>\n"
        << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "\" height=\"" << height
        << "\" viewBox=\"0 0 " << width << ' ' << height << "\">\n";

    // Edges first so boxes are drawn on top.
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const AVLNode* kids[2] = {nodes[i].node->left, nodes[i].node->right};
        for (const AVLNode* k : kids) {
            std::size_t j = 0;
            if (k != nullptr && index.get(k, j)) {
                out << "<line x1=\"" << x(i) << "\" y1=\"" << y(i) + boxH / 2 << "\" x2=\"" << x(j) << "\" y2=\""
                    << y(j) - boxH / 2 << "\" stroke=\"#888\" stroke-width=\"1.5\"/>\n";
            }
        }
    }
    // Root labels with arrows.
    const AVLNode* roots[2] = {a, b};
    const int versionsShown[2] = {va, vb};
    for (int r = 0; r < (two ? 2 : 1); ++r) {
        std::size_t i = 0;
        if (roots[r] == nullptr || !index.get(roots[r], i)) continue;
        const int lx = x(i) + (r == 0 ? -40 : 40);
        out << "<text x=\"" << lx << "\" y=\"" << margin << "\" text-anchor=\"middle\" font-weight=\"bold\">v"
            << versionsShown[r] << "</text>\n<line x1=\"" << lx << "\" y1=\"" << margin + 6 << "\" x2=\"" << x(i)
            << "\" y2=\"" << y(i) - boxH / 2 << "\" stroke=\"#222\" stroke-width=\"2\"/>\n";
    }
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const AVLNode* n = nodes[i].node;
        const std::string kind = kindOf(n, inA, inB, two);
        const char* fill = kind == "shared" ? "#d9d9d9" : (kind == "new" ? "#a7e3a1" : "#f4b6b6");
        out << "<g><title>" << escapeHtml(n->key) << " = " << escapeHtml(n->deleted ? "[deleted]" : n->value)
            << " (born in v" << n->bornIn << ")</title><rect x=\"" << x(i) - boxW / 2 << "\" y=\"" << y(i) - boxH / 2
            << "\" width=\"" << boxW << "\" height=\"" << boxH << "\" rx=\"6\" fill=\"" << fill
            << "\" stroke=\"#555\"/><text x=\"" << x(i) << "\" y=\"" << y(i) - 2
            << "\" text-anchor=\"middle\" font-size=\"10\">" << escapeHtml(shorten(n->key, 10)) << "</text><text x=\""
            << x(i) << "\" y=\"" << y(i) + 11 << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#444\">"
            << escapeHtml(n->deleted ? "[deleted]" : shorten(n->value, 10)) << "</text></g>\n";
    }
    out << "</svg>\n<p>Generated by ChronoDB EXPORT. Hover a box to see its full key, value and the version that created it.</p>\n"
        << "</body></html>\n";
    return static_cast<bool>(out);
}

}  // namespace exporter
