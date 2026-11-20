#pragma once
// Theme — colour tokens and sizes from gui/design/DESIGN_SPEC.md §2 and §4 (GUI-02).
// Black, white and grey only: status is shown by fill / outline / dash, never by colour.

#include "imgui.h"

namespace theme {

/// r,g,b in 0..255 and alpha in 0..1 -> packed ImGui colour. O(1).
inline ImU32 rgba(int r, int g, int b, float a) {
    return IM_COL32(r, g, b, static_cast<int>(a * 255.0f + 0.5f));
}
/// Same colour with its alpha multiplied by f (0..1). O(1).
ImU32 fade(ImU32 colour, float f);

// §2 colour tokens
const ImU32 BG_TOP        = IM_COL32(0xD6, 0xD6, 0xD9, 255);
const ImU32 BG_BOTTOM     = IM_COL32(0xC4, 0xC4, 0xC8, 255);
const ImU32 GLASS         = rgba(255, 255, 255, 0.46f);
const ImU32 GLASS_STRONG  = rgba(255, 255, 255, 0.72f);
const ImU32 GLASS_SOLID   = rgba(255, 255, 255, 0.90f);
const ImU32 GLASS_EDGE    = rgba(255, 255, 255, 0.70f);
const ImU32 DARK          = rgba(0x14, 0x14, 0x17, 0.84f);
const ImU32 DARK_EDGE     = rgba(255, 255, 255, 0.10f);
const ImU32 DARK_INSET    = rgba(255, 255, 255, 0.08f);
const ImU32 INK           = IM_COL32(0x0F, 0x0F, 0x11, 255);
const ImU32 TEXT          = IM_COL32(0x12, 0x12, 0x14, 255);
const ImU32 MUTED         = IM_COL32(0x5F, 0x5F, 0x66, 255);
const ImU32 FAINT         = IM_COL32(0x9A, 0x9A, 0xA1, 255);
const ImU32 ON_DARK       = IM_COL32(0xF2, 0xF2, 0xF3, 255);
const ImU32 ON_DARK_MUTED = IM_COL32(0xA2, 0xA2, 0xA9, 255);
const ImU32 WHITE         = IM_COL32(255, 255, 255, 255);
const ImU32 GRAD_DARK_A   = IM_COL32(0x11, 0x11, 0x13, 255);   // progress gradient on light
const ImU32 GRAD_DARK_B   = IM_COL32(0x6B, 0x6B, 0x73, 255);
const ImU32 GRAD_LIGHT_A  = IM_COL32(0xFF, 0xFF, 0xFF, 255);   // progress gradient on dark
const ImU32 GRAD_LIGHT_B  = IM_COL32(0xA1, 0xA1, 0xAA, 255);
const ImU32 WORD_TOP      = IM_COL32(0x12, 0x12, 0x14, 255);   // hero wordmark gradient
const ImU32 WORD_BOTTOM   = IM_COL32(0x8D, 0x8D, 0x95, 255);

// §4 shapes and spacing
constexpr float PAGE_MAX      = 1440.0f;
constexpr float SIDE_PAD      = 28.0f;
constexpr float GAP           = 16.0f;
constexpr float SECTION_GAP   = 70.0f;
constexpr float R_CARD        = 30.0f;
constexpr float R_VERSION     = 24.0f;
constexpr float R_INSET       = 20.0f;
constexpr float R_TILE        = 22.0f;
constexpr float TOPBAR_H      = 68.0f;
constexpr float TOPBAR_Y      = 12.0f;
constexpr float PILL_H        = 44.0f;
constexpr float PILL_SMALL_H  = 34.0f;
constexpr float ROUND         = 46.0f;
constexpr float ROUND_SMALL   = 34.0f;
constexpr float STACK_BELOW   = 1180.0f;   // §8: grids stack below this window width

/// ImGui style for the few built-in widgets we use (popups, text input, scrollbar). O(1).
void applyImGuiStyle();

}  // namespace theme
