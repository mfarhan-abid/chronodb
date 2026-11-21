#include "chronodb_gui/Widgets.h"

#include <cfloat>

#include "imgui_internal.h"

#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Theme.h"

// GUI-02 widgets. Hit-testing uses ImGui::InvisibleButton at screen positions; everything visible is drawn with the
// window draw list so the scroll reveal can fade and move it.

namespace ui {

namespace {

ImDrawList* drawList() { return ImGui::GetWindowDrawList(); }

// Horizontal or vertical gradient over the vertices added since `start` (keeps each vertex's alpha).
void shade(ImDrawList* dl, int start, ImVec2 a, ImVec2 b, ImU32 ca, ImU32 cb) {
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, start, dl->VtxBuffer.Size, a, b, ca, cb);
}

}  // namespace

float textWidth(ImFont* font, float size, const std::string& t) {
    return font->CalcTextSizeA(size, FLT_MAX, 0.0f, t.c_str()).x;
}

void text(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 colour, const std::string& t, float align) {
    if (align != 0.0f) pos.x -= textWidth(font, size, t) * align;
    dl->AddText(font, size, ImVec2(static_cast<float>(static_cast<int>(pos.x)), static_cast<float>(static_cast<int>(pos.y))),
                colour, t.c_str());
}

void spacedText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 colour, const std::string& t,
                float tracking, float align) {
    // Walk whole UTF-8 characters (a middle dot is two bytes), adding `tracking` pixels after each one.
    const char* const begin = t.c_str();
    const char* const end = begin + t.size();
    float total = 0.0f;
    for (const char* p = begin; p < end;) {
        unsigned int c = 0;
        const int n = ImTextCharFromUtf8(&c, p, end);
        total += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + n).x + tracking;
        p += n > 0 ? n : 1;
    }
    total -= tracking;
    float x = pos.x - total * align;
    for (const char* p = begin; p < end;) {
        unsigned int c = 0;
        const int n = ImTextCharFromUtf8(&c, p, end);
        const int len = n > 0 ? n : 1;
        dl->AddText(font, size, ImVec2(x, pos.y), colour, p, p + len);
        x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x + tracking;
        p += len;
    }
}

std::string ellipsize(ImFont* font, float size, const std::string& t, float maxWidth) {
    if (textWidth(font, size, t) <= maxWidth) return t;
    std::string s = t;
    while (!s.empty() && textWidth(font, size, s + "\xE2\x80\xA6") > maxWidth) s.pop_back();
    return s + "\xE2\x80\xA6";
}

bool hit(const char* id, ImVec2 min, ImVec2 max, bool* hovered) {
    ImGui::SetCursorScreenPos(min);
    const ImVec2 size(max.x - min.x > 1 ? max.x - min.x : 1, max.y - min.y > 1 ? max.y - min.y : 1);
    const bool clicked = ImGui::InvisibleButton(id, size);
    if (hovered) *hovered = ImGui::IsItemHovered();
    return clicked;
}

float pillWidth(const std::string& label, bool large) {
    const fonts::Set& f = fonts::get();
    return textWidth(large ? f.ui : f.small, large ? 15.0f : 13.0f, label) + (large ? 44.0f : 32.0f);
}

bool pill(const char* id, ImVec2 pos, const std::string& label, Tone tone, bool large, float width, bool disabled) {
    const fonts::Set& f = fonts::get();
    const float h = large ? theme::PILL_H : theme::PILL_SMALL_H;
    const float w = width > 0 ? width : pillWidth(label, large);
    bool hovered = false;
    const bool clicked = hit(id, pos, ImVec2(pos.x + w, pos.y + h), &hovered);
    if (hovered && !disabled) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    const float lift = hovered && !disabled ? 1.4f : 0.0f;   // 2 px in the spec, 30% calmer
    const ImVec2 a(pos.x, pos.y - lift), b(pos.x + w, pos.y + h - lift);
    const float alpha = disabled ? 0.4f : 1.0f;
    ImDrawList* dl = drawList();
    ImU32 fg = theme::INK;
    switch (tone) {
        case Tone::Ink:
            dl->AddRectFilled(ImVec2(a.x, a.y + 3), ImVec2(b.x, b.y + 3), theme::rgba(0, 0, 0, 0.10f * alpha), h * 0.5f);
            dl->AddRectFilled(a, b, theme::fade(theme::INK, alpha), h * 0.5f);
            fg = theme::WHITE;
            break;
        case Tone::Light:
            glass::panel(dl, a, b, glass::Style::Solid, h * 0.5f, alpha, false);
            break;
        case Tone::Ghost:
            dl->AddRectFilled(a, b, theme::rgba(255, 255, 255, (hovered ? 0.55f : 0.35f) * alpha), h * 0.5f);
            dl->AddRect(a, b, theme::rgba(18, 18, 20, 0.12f * alpha), h * 0.5f);
            break;
        case Tone::OnDark:
            dl->AddRectFilled(a, b, theme::rgba(255, 255, 255, (hovered ? 0.16f : 0.10f) * alpha), h * 0.5f);
            dl->AddRect(a, b, theme::rgba(255, 255, 255, 0.14f * alpha), h * 0.5f);
            fg = theme::ON_DARK;
            break;
    }
    const float size = large ? 15.0f : 13.0f;
    text(dl, large ? f.ui : f.small, size, ImVec2((a.x + b.x) * 0.5f, a.y + (h - size) * 0.5f - 1.0f),
         theme::fade(fg, alpha), label, 0.5f);
    return clicked && !disabled;
}

bool roundButton(const char* id, ImVec2 c, float d, const char* icon, Tone tone, bool disabled) {
    const fonts::Set& f = fonts::get();
    bool hovered = false;
    const bool clicked = hit(id, ImVec2(c.x - d * 0.5f, c.y - d * 0.5f), ImVec2(c.x + d * 0.5f, c.y + d * 0.5f), &hovered);
    if (hovered && !disabled) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    const float lift = hovered && !disabled ? 1.4f : 0.0f;
    const ImVec2 p(c.x, c.y - lift);
    const float alpha = disabled ? 0.38f : 1.0f;
    ImDrawList* dl = drawList();
    ImU32 fg = theme::INK;
    switch (tone) {
        case Tone::Ink:
            dl->AddCircleFilled(ImVec2(p.x, p.y + 3), d * 0.5f, theme::rgba(0, 0, 0, 0.10f * alpha), 48);
            dl->AddCircleFilled(p, d * 0.5f, theme::fade(theme::INK, alpha), 48);
            fg = theme::WHITE;
            break;
        case Tone::Light:
            dl->AddCircleFilled(ImVec2(p.x, p.y + 3), d * 0.5f, theme::rgba(0, 0, 0, 0.06f * alpha), 48);
            dl->AddCircleFilled(p, d * 0.5f, theme::rgba(255, 255, 255, 0.92f * alpha), 48);
            break;
        case Tone::Ghost:
            dl->AddCircleFilled(p, d * 0.5f, theme::rgba(255, 255, 255, (hovered ? 0.6f : 0.4f) * alpha), 48);
            dl->AddCircle(p, d * 0.5f, theme::rgba(18, 18, 20, 0.10f * alpha), 48);
            break;
        case Tone::OnDark:
            dl->AddCircleFilled(p, d * 0.5f, theme::rgba(255, 255, 255, (hovered ? 0.16f : 0.10f) * alpha), 48);
            dl->AddCircle(p, d * 0.5f, theme::rgba(255, 255, 255, 0.16f * alpha), 48);
            fg = theme::ON_DARK;
            break;
    }
    const float size = d >= 60 ? 22.0f : (d >= 44 ? 17.0f : 14.0f);
    const float w = textWidth(f.ui, size, icon);
    dl->AddText(f.ui, size, ImVec2(p.x - w * 0.5f, p.y - size * 0.52f), theme::fade(fg, alpha), icon);
    return clicked && !disabled;
}

bool chip(const char* id, ImVec2 pos, const std::string& label, bool selected, bool onDark, float height) {
    const fonts::Set& f = fonts::get();
    const float w = textWidth(f.ui, 14.0f, label) + 30.0f;
    bool hovered = false;
    const bool clicked = hit(id, pos, ImVec2(pos.x + w, pos.y + height), &hovered);
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ImDrawList* dl = drawList();
    ImU32 bg, fg;
    if (onDark) {
        bg = selected ? theme::WHITE : theme::rgba(255, 255, 255, hovered ? 0.16f : 0.10f);
        fg = selected ? theme::INK : theme::ON_DARK;
    } else {
        bg = selected ? theme::INK : theme::rgba(255, 255, 255, hovered ? 0.85f : 0.62f);
        fg = selected ? theme::WHITE : theme::TEXT;
    }
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + height), bg, height * 0.5f);
    text(dl, f.ui, 14.0f, ImVec2(pos.x + w * 0.5f, pos.y + (height - 14.0f) * 0.5f - 1.0f), fg, label, 0.5f);
    return clicked;
}

bool segmented(const char* id, ImVec2 min, ImVec2 max, const char* const* labels, int count, int& selected, bool onDark) {
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = drawList();
    const float h = max.y - min.y;
    dl->AddRectFilled(min, max, onDark ? theme::rgba(255, 255, 255, 0.08f) : theme::rgba(255, 255, 255, 0.55f), h * 0.5f);
    float total = 0.0f;
    for (int i = 0; i < count; ++i) total += textWidth(f.ui, 14.0f, labels[i]) + 26.0f;
    const float extra = (max.x - min.x - 8.0f - total) / static_cast<float>(count);
    float x = min.x + 4.0f;
    bool changed = false;
    ImGui::PushID(id);
    for (int i = 0; i < count; ++i) {
        const float w = textWidth(f.ui, 14.0f, labels[i]) + 26.0f + (extra > 0 ? extra : 0.0f);
        const ImVec2 a(x, min.y + 4.0f), b(x + w, max.y - 4.0f);
        ImGui::PushID(i);
        bool hovered = false;
        if (hit("seg", a, b, &hovered) && selected != i) { selected = i; changed = true; }
        ImGui::PopID();
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImU32 fg = onDark ? theme::ON_DARK_MUTED : theme::MUTED;
        if (selected == i) {
            dl->AddRectFilled(a, b, onDark ? theme::WHITE : theme::INK, (b.y - a.y) * 0.5f);
            fg = onDark ? theme::INK : theme::WHITE;
        }
        text(dl, f.ui, 14.0f, ImVec2((a.x + b.x) * 0.5f, a.y + (b.y - a.y - 14.0f) * 0.5f - 1.0f), fg, labels[i], 0.5f);
        x += w;
    }
    ImGui::PopID();
    return changed;
}

void dashedRect(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 colour, float rounding, float dash) {
    dl->PathRect(min, max, rounding);
    ImVector<ImVec2> pts;
    pts.swap(dl->_Path);
    dl->PathClear();
    if (pts.Size < 2) return;
    pts.push_back(pts[0]);
    bool on = true;
    float left = dash;
    for (int i = 0; i + 1 < pts.Size; ++i) {
        ImVec2 a = pts[i];
        const ImVec2 b = pts[i + 1];
        float seg = ImSqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
        while (seg > 0.0f) {
            const float step = seg < left ? seg : left;
            const ImVec2 n(a.x + (b.x - a.x) * (step / seg), a.y + (b.y - a.y) * (step / seg));
            if (on) dl->AddLine(a, n, colour, 1.2f);
            a = n;
            seg -= step;
            left -= step;
            if (left <= 0.0f) { on = !on; left = dash; }
        }
    }
}

void tag(ImDrawList* dl, ImVec2 pos, const std::string& label, TagKind kind, bool onDark) {
    const fonts::Set& f = fonts::get();
    const float w = textWidth(f.small, 12.0f, label) + 22.0f, h = 24.0f;
    const ImVec2 b(pos.x + w, pos.y + h);
    ImU32 fg = onDark ? theme::ON_DARK : theme::TEXT;
    switch (kind) {
        case TagKind::Added:
            dl->AddRectFilled(pos, b, theme::WHITE, h * 0.5f);
            dl->AddRect(pos, b, theme::rgba(18, 18, 20, 0.08f), h * 0.5f);
            fg = theme::INK;
            break;
        case TagKind::Changed:
            dl->AddRectFilled(pos, b, onDark ? theme::rgba(255, 255, 255, 0.08f) : theme::rgba(18, 18, 20, 0.06f), h * 0.5f);
            dl->AddRect(pos, b, onDark ? theme::rgba(255, 255, 255, 0.45f) : theme::rgba(18, 18, 20, 0.35f), h * 0.5f, 0, 1.2f);
            break;
        case TagKind::Removed:
            dashedRect(dl, pos, b, onDark ? theme::rgba(255, 255, 255, 0.6f) : theme::rgba(18, 18, 20, 0.5f), h * 0.5f);
            break;
        case TagKind::Neutral:
            dl->AddRectFilled(pos, b, onDark ? theme::rgba(255, 255, 255, 0.12f) : theme::rgba(18, 18, 20, 0.06f), h * 0.5f);
            dl->AddRect(pos, b, onDark ? theme::rgba(255, 255, 255, 0.18f) : theme::rgba(18, 18, 20, 0.16f), h * 0.5f);
            break;
        case TagKind::Forged:
            dl->AddRectFilled(pos, b, theme::INK, 6.0f);
            fg = theme::WHITE;
            break;
    }
    text(dl, f.small, 12.0f, ImVec2(pos.x + w * 0.5f, pos.y + 5.0f), fg, label, 0.5f);
}

void avatar(ImDrawList* dl, ImVec2 c, float d, const std::string& initials, bool light) {
    const fonts::Set& f = fonts::get();
    dl->AddCircleFilled(c, d * 0.5f, light ? theme::WHITE : theme::INK, 40);
    text(dl, f.bold, d * 0.32f, ImVec2(c.x, c.y - d * 0.19f), light ? theme::INK : theme::WHITE, initials, 0.5f);
}

void progress(ImDrawList* dl, ImVec2 min, ImVec2 max, float fraction, bool onDark) {
    const float h = max.y - min.y;
    dl->AddRectFilled(min, max, onDark ? theme::rgba(255, 255, 255, 0.14f) : theme::rgba(18, 18, 20, 0.10f), h * 0.5f);
    if (fraction <= 0.0f) return;
    if (fraction > 1.0f) fraction = 1.0f;
    const ImVec2 b(min.x + (max.x - min.x) * fraction, max.y);
    const int start = dl->VtxBuffer.Size;
    dl->AddRectFilled(min, ImVec2(b.x < min.x + h ? min.x + h : b.x, b.y), theme::WHITE, h * 0.5f);
    if (onDark) shade(dl, start, min, ImVec2(max.x, min.y), theme::GRAD_LIGHT_A, theme::GRAD_LIGHT_B);
    else shade(dl, start, min, ImVec2(max.x, min.y), theme::GRAD_DARK_A, theme::GRAD_DARK_B);
}

void tile(ImDrawList* dl, ImVec2 min, ImVec2 max, const std::string& label, const std::string& value, float fill) {
    const fonts::Set& f = fonts::get();
    dl->AddRectFilled(min, max, theme::rgba(255, 255, 255, 0.92f), theme::R_TILE);
    const float top = min.y + (max.y - min.y) * (1.0f - fill);
    const int start = dl->VtxBuffer.Size;
    dl->AddRectFilled(ImVec2(min.x, top), max, theme::WHITE, theme::R_TILE, ImDrawFlags_RoundCornersBottom);
    shade(dl, start, ImVec2(min.x, top), ImVec2(min.x, max.y), theme::rgba(232, 232, 235, 1.0f), theme::rgba(0x8D, 0x8D, 0x95, 1.0f));
    text(dl, f.ui, 14.0f, ImVec2((min.x + max.x) * 0.5f, min.y + 20.0f), theme::TEXT, label, 0.5f);
    text(dl, f.num, 30.0f, ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f - 6.0f), theme::INK, value, 0.5f);
}

bool stepper(const char* id, ImVec2 pos, int& value, int lo, int hi) {
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = drawList();
    ImGui::PushID(id);
    bool changed = false;
    if (roundButton("minus", ImVec2(pos.x + 17, pos.y + 17), 34, fonts::icon::MINUS, Tone::Ghost, value <= lo)) { --value; changed = true; }
    text(dl, f.num, 26.0f, ImVec2(pos.x + 70, pos.y + 2), theme::INK, std::to_string(value), 0.5f);
    if (roundButton("plus", ImVec2(pos.x + 123, pos.y + 17), 34, fonts::icon::PLUS, Tone::Ink, value >= hi)) { ++value; changed = true; }
    ImGui::PopID();
    return changed;
}

void openPopover(const char* id) {
    ImGui::OpenPopup(id);
}

bool beginPopover(const char* id, ImVec2 anchor, ImVec2 size, bool dark) {
    ImGui::SetNextWindowPos(anchor);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 18));
    const bool open = ImGui::BeginPopup(id, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                                ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar();
    if (open) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetWindowPos();
        glass::panel(dl, p, ImVec2(p.x + size.x, p.y + size.y), dark ? glass::Style::Dark : glass::Style::Solid, 24.0f);
    }
    return open;
}

void endPopover() {
    ImGui::EndPopup();
}

}  // namespace ui
