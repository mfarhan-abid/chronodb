#pragma once
// Glass — the frosted-glass look without real blur (GUI-02, DESIGN_SPEC §5):
// gradient background + soft blobs, layered shadow, translucent rounded body, 1 px edge, top highlight.

#include "imgui.h"

namespace glass {

enum class Style {
    Light,       // 46% white card
    Dark,        // 84% near-black card
    Strong,      // 72% white inset / row / version card (on light or dark)
    Solid,       // 90% white (selected chips, tiles)
    DarkInset,   // 8% white inset on dark cards
};

/// Page background: vertical gradient and four blurred blobs (concentric low-alpha circles). O(1) draw calls.
void background(ImDrawList* dl, ImVec2 min, ImVec2 max, double time);
/// One glass panel: shadow, body, edge and (light styles) highlight. alpha scales the whole panel. O(1).
void panel(ImDrawList* dl, ImVec2 min, ImVec2 max, Style style, float rounding, float alpha = 1.0f, bool shadow = true);

}  // namespace glass
