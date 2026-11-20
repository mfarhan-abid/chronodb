#include "chronodb_gui/Glass.h"

#include <cmath>

#include "chronodb_gui/Theme.h"

// GUI-02 (DESIGN_SPEC §5). ImGui cannot blur what is behind a window, so the glass is built from layers that read as
// frosted glass on this soft grey background.

namespace glass {

namespace {

// A blurred spot: 48 concentric circles (the spec's ~24, doubled to hide banding on Retina) with very low alpha; the overlaps make a soft centre and a fading rim.
void blob(ImDrawList* dl, ImVec2 c, float radius, int r, int g, int b, float alphaEach) {
    for (int i = 48; i >= 1; --i) {
        const float rr = radius * static_cast<float>(i) / 48.0f;
        dl->AddCircleFilled(c, rr, theme::rgba(r, g, b, alphaEach), 64);
    }
}

}  // namespace

void background(ImDrawList* dl, ImVec2 min, ImVec2 max, double time) {
    dl->AddRectFilledMultiColor(min, max, theme::BG_TOP, theme::BG_TOP, theme::BG_BOTTOM, theme::BG_BOTTOM);
    const float w = max.x - min.x, h = max.y - min.y;
    const float drift = static_cast<float>(std::sin(time * 0.15)) * 18.0f;
    blob(dl, ImVec2(min.x + w * 0.18f + drift, min.y + h * 0.20f), w * 0.30f, 255, 255, 255, 0.016f);
    blob(dl, ImVec2(min.x + w * 0.80f - drift, min.y + h * 0.12f), w * 0.26f, 255, 255, 255, 0.018f);
    blob(dl, ImVec2(min.x + w * 0.55f, min.y + h * 0.85f + drift), w * 0.34f, 255, 255, 255, 0.014f);
    blob(dl, ImVec2(min.x + w * 0.92f, min.y + h * 0.70f), w * 0.22f, 0x9A, 0x9A, 0xA1, 0.009f);
}

void panel(ImDrawList* dl, ImVec2 min, ImVec2 max, Style style, float rounding, float alpha, bool shadow) {
    if (shadow) {                                     // 6 expanding rects, 1.5% each, 8 px down
        for (int i = 1; i <= 6; ++i) {
            const float e = static_cast<float>(i) * 3.0f;
            dl->AddRectFilled(ImVec2(min.x - e, min.y - e + 8), ImVec2(max.x + e, max.y + e + 8),
                              theme::rgba(20, 20, 24, 0.015f * alpha), rounding + e);
        }
    }
    ImU32 body = theme::GLASS, edge = theme::GLASS_EDGE;
    bool light = true;
    switch (style) {
        case Style::Light: break;
        case Style::Dark: body = theme::DARK; edge = theme::DARK_EDGE; light = false; break;
        case Style::Strong: body = theme::GLASS_STRONG; break;
        case Style::Solid: body = theme::GLASS_SOLID; break;
        case Style::DarkInset: body = theme::DARK_INSET; edge = theme::DARK_EDGE; light = false; break;
    }
    dl->AddRectFilled(min, max, theme::fade(body, alpha), rounding);
    dl->AddRect(min, max, theme::fade(edge, alpha), rounding, 0, 1.0f);
    if (light && max.x - min.x > rounding * 2.0f) {   // top highlight
        dl->AddLine(ImVec2(min.x + rounding * 0.8f, min.y + 1.0f), ImVec2(max.x - rounding * 0.8f, min.y + 1.0f),
                    theme::rgba(255, 255, 255, 0.8f * alpha), 1.0f);
    }
}

}  // namespace glass
