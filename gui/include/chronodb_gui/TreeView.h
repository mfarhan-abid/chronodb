#pragma once
// TreeView — draws a version's AVL tree: x = in-order index, y = depth (GUI-03/05, DESIGN_SPEC §7.4).
// Nodes are matched by KEY between frames, so when the tree changes (a rotation, another version) every node glides
// to its new place over 0.55 s instead of jumping. "New vs shared" is decided with our PointerSet.

#include <string>

#include "imgui.h"

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

namespace gui {

class TreeView {
public:
    struct Options {
        bool dark = true;              // dark card (white nodes) or light card (black nodes)
        float nodeDiameter = 58.0f;
        float maxNodeDiameter = 58.0f;
        float labelSize = 12.0f;
        bool labels = true;
        const AVLNode* compareWith = nullptr;   // nodes reachable from it are "shared" (outlined)
        bool allNew = false;           // compareWith == nullptr: draw every node filled (true) or outlined (false)
        std::string ringKey;           // current node in the step player: white ring
        std::string imbalanceKey;      // imbalanced node: thick ring with a dark halo
        std::string selectedKey;       // selected key: small dot under the node
        float animSeconds = 0.78f;             // 0.55 s in the spec, 30% calmer on request
        int maxDepth = 6;              // deeper nodes are not drawn (keeps big trees readable)
    };

    /// Draws root inside [min, max]. Returns how many nodes were drawn. O(n log n) for the position lookups.
    int draw(ImDrawList* dl, ImVec2 min, ImVec2 max, const AVLNode* root, const Options& options);
    /// Short label of a key for a 58 px circle: "25k-0612:DS" -> "0612", "99k-0000:DS" -> "99k". O(len).
    static std::string shortLabel(const std::string& key);
    /// Forget all positions (next draw places nodes without animation). O(1).
    void reset();

private:
    struct Placed {
        std::string key;
        float x, y;              // current animated position (relative 0..1 units resolved per frame)
        float fromX, fromY, toX, toY;
        double start;
        bool seen;
    };
    DynamicArray<Placed> placed;
    Placed* find(const std::string& key);
};

}  // namespace gui
