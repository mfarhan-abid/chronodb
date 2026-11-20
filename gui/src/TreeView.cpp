#include "chronodb_gui/TreeView.h"

#include "chronodb/PointerSet.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-03 / GUI-05 (DESIGN_SPEC §7.4). Layout: x = in-order index, y = depth, so the picture is exactly the BST order.
// Positions are stored in normalised units (in-order slot, depth) per KEY, so a node that moves between two trees
// (a rotation, or another version) glides there over 0.55 s with ease-out.

namespace gui {

namespace {

struct Slot {
    const AVLNode* node;
    int depth;
    int parent;          // index of the parent slot, -1 for the root
};

// In-order walk: returns this node's slot index. Deeper nodes than maxDepth are skipped. O(n).
int collect(const AVLNode* n, int depth, int parent, int maxDepth, DynamicArray<Slot>& out) {
    if (n == nullptr || depth > maxDepth) return -1;
    const int leftFirst = static_cast<int>(out.size());
    collect(n->left, depth + 1, -2, maxDepth, out);           // parent patched below
    const int me = static_cast<int>(out.size());
    out.push_back(Slot{n, depth, parent});
    for (int i = leftFirst; i < me; ++i) if (out[static_cast<std::size_t>(i)].parent == -2) out[static_cast<std::size_t>(i)].parent = me;
    const int rightFirst = static_cast<int>(out.size());
    collect(n->right, depth + 1, -2, maxDepth, out);
    for (int i = rightFirst; i < static_cast<int>(out.size()); ++i) if (out[static_cast<std::size_t>(i)].parent == -2) out[static_cast<std::size_t>(i)].parent = me;
    return me;
}

void addAll(PointerSet& set, const AVLNode* n) {
    if (n == nullptr || !set.insert(n)) return;
    addAll(set, n->left);
    addAll(set, n->right);
}

}  // namespace

std::string TreeView::shortLabel(const std::string& key) {
    std::string base = key.substr(0, key.find(':'));
    const std::size_t dash = base.find('-');
    if (dash != std::string::npos) {
        const std::string tail = base.substr(dash + 1);
        bool zeros = !tail.empty();
        for (char c : tail) if (c != '0') zeros = false;
        base = zeros ? base.substr(0, dash) : tail;
    }
    return base.size() > 5 ? base.substr(0, 4) + "\xE2\x80\xA6" : base;
}

void TreeView::reset() {
    placed.clear();
}

TreeView::Placed* TreeView::find(const std::string& key) {
    for (std::size_t i = 0; i < placed.size(); ++i) if (placed[i].key == key) return &placed[i];
    return nullptr;
}

int TreeView::draw(ImDrawList* dl, ImVec2 min, ImVec2 max, const AVLNode* root, const Options& o) {
    const fonts::Set& f = fonts::get();
    DynamicArray<Slot> slots;
    collect(root, 0, -1, o.maxDepth, slots);
    const int n = static_cast<int>(slots.size());
    for (std::size_t i = 0; i < placed.size(); ++i) placed[i].seen = false;
    if (n == 0) {
        ui::text(dl, f.ui, 15.0f, ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f - 8.0f),
                 o.dark ? theme::ON_DARK_MUTED : theme::MUTED, "(empty tree)", 0.5f);
        placed.clear();
        return 0;
    }
    int deepest = 0;
    for (int i = 0; i < n; ++i) if (slots[static_cast<std::size_t>(i)].depth > deepest) deepest = slots[static_cast<std::size_t>(i)].depth;

    const float w = max.x - min.x, h = max.y - min.y;
    float d = o.nodeDiameter;
    const float slotW = w / static_cast<float>(n);
    if (d > slotW * 0.92f) d = slotW * 0.92f;
    if (d > o.maxNodeDiameter) d = o.maxNodeDiameter;
    if (d < 10.0f) d = 10.0f;
    const float levelH = deepest == 0 ? 0.0f : (h - d) / static_cast<float>(deepest);
    const float level = levelH > d * 1.6f ? d * 1.6f : levelH;
    const float topPad = (h - d - level * static_cast<float>(deepest)) * 0.5f;

    // Animated positions per key (normalised: x in slots, y in levels).
    const double now = motion::now();
    DynamicArray<ImVec2> pos;
    for (int i = 0; i < n; ++i) {
        const Slot& s = slots[static_cast<std::size_t>(i)];
        const float tx = static_cast<float>(i) + 0.5f, ty = static_cast<float>(s.depth);
        Placed* p = find(s.node->key);
        if (p == nullptr) {
            placed.push_back(Placed{s.node->key, tx, ty, tx, ty, tx, ty, now, true});
            p = &placed.back();
        } else if (p->toX != tx || p->toY != ty) {
            p->fromX = p->x; p->fromY = p->y; p->toX = tx; p->toY = ty; p->start = now;
        }
        const float k = motion::easeOut(static_cast<float>((now - p->start) / o.animSeconds));
        p->x = p->fromX + (p->toX - p->fromX) * k;
        p->y = p->fromY + (p->toY - p->fromY) * k;
        p->seen = true;
        pos.push_back(ImVec2(min.x + p->x * slotW, min.y + topPad + d * 0.5f + p->y * level));
    }
    // Forget keys that are no longer in the tree.
    DynamicArray<Placed> kept;
    for (std::size_t i = 0; i < placed.size(); ++i) if (placed[i].seen) kept.push_back(placed[i]);
    placed = kept;

    PointerSet shared;
    addAll(shared, o.compareWith);
    auto isNew = [&](const AVLNode* node) { return o.compareWith == nullptr ? o.allNew : !shared.contains(node); };

    // Edges first.
    for (int i = 0; i < n; ++i) {
        const Slot& s = slots[static_cast<std::size_t>(i)];
        if (s.parent < 0) continue;
        const bool fresh = isNew(s.node) && isNew(slots[static_cast<std::size_t>(s.parent)].node);
        ImU32 col;
        if (o.dark) col = fresh ? theme::rgba(255, 255, 255, 0.85f) : theme::rgba(255, 255, 255, 0.32f);
        else col = fresh ? theme::rgba(18, 18, 20, 0.9f) : theme::rgba(18, 18, 20, 0.35f);
        dl->AddLine(pos[static_cast<std::size_t>(s.parent)], pos[static_cast<std::size_t>(i)], col, fresh ? 2.2f : 1.3f);
    }
    // Nodes.
    const float r = d * 0.5f;
    const float labelSize = d < 36.0f ? (d < 22.0f ? 0.0f : 10.0f) : o.labelSize;
    for (int i = 0; i < n; ++i) {
        const AVLNode* node = slots[static_cast<std::size_t>(i)].node;
        const ImVec2 c = pos[static_cast<std::size_t>(i)];
        const bool fresh = isNew(node);
        if (!o.imbalanceKey.empty() && node->key == o.imbalanceKey) {
            dl->AddCircleFilled(c, r + 12.0f, theme::rgba(0, 0, 0, 0.35f), 48);
            dl->AddCircle(c, r + 7.0f, theme::WHITE, 48, 5.0f);
        } else if (!o.ringKey.empty() && node->key == o.ringKey) {
            dl->AddCircle(c, r + 6.0f, o.dark ? theme::WHITE : theme::INK, 48, 2.5f);
        }
        ImU32 fill, edge, fg;
        if (o.dark) {
            fill = fresh ? theme::rgba(245, 245, 246, 1.0f) : theme::rgba(255, 255, 255, 0.06f);
            edge = fresh ? theme::WHITE : theme::rgba(255, 255, 255, 0.45f);
            fg = fresh ? theme::INK : theme::ON_DARK;
        } else {
            dl->AddCircleFilled(ImVec2(c.x, c.y + 5.0f), r + 2.0f, theme::rgba(0, 0, 0, 0.07f), 40);
            fill = fresh ? theme::INK : theme::rgba(255, 255, 255, 0.88f);
            edge = fresh ? theme::INK : theme::rgba(18, 18, 20, 0.22f);
            fg = fresh ? theme::WHITE : theme::TEXT;
        }
        if (node->deleted) {
            dl->AddCircleFilled(c, r, theme::fade(fill, 0.35f), 40);
            dl->AddCircle(c, r, theme::fade(edge, 0.5f), 40, 1.2f);
        } else {
            dl->AddCircleFilled(c, r, fill, 40);
            dl->AddCircle(c, r, edge, 40, 1.2f);
        }
        if (o.labels && labelSize > 0.0f) {
            const std::string label = shortLabel(node->key);
            ui::text(dl, f.small, labelSize, ImVec2(c.x, c.y - labelSize * 0.58f), node->deleted ? theme::fade(fg, 0.5f) : fg, label, 0.5f);
        }
        if (!o.selectedKey.empty() && node->key == o.selectedKey) {
            dl->AddCircleFilled(ImVec2(c.x, c.y + r + 7.0f), 3.0f, o.dark ? theme::WHITE : theme::INK, 12);
        }
    }
    return n;
}

}  // namespace gui
