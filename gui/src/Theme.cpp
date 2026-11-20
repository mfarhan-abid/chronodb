#include "chronodb_gui/Theme.h"

// GUI-02: colour helpers and the style of ImGui's own widgets (only popups, text fields and the scrollbar are used).

namespace theme {

ImU32 fade(ImU32 colour, float f) {
    const int a = static_cast<int>(((colour >> IM_COL32_A_SHIFT) & 0xFF) * f + 0.5f);
    return (colour & ~IM_COL32_A_MASK) | (static_cast<ImU32>(a < 0 ? 0 : (a > 255 ? 255 : a)) << IM_COL32_A_SHIFT);
}

void applyImGuiStyle() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowPadding = ImVec2(0, 0);
    s.WindowBorderSize = 0.0f;
    s.PopupBorderSize = 0.0f;
    s.PopupRounding = 24.0f;
    s.FrameRounding = 14.0f;
    s.FramePadding = ImVec2(14, 10);
    s.ItemSpacing = ImVec2(8, 8);
    s.ScrollbarSize = 8.0f;
    s.ScrollbarRounding = 8.0f;
    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(TEXT);
    c[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(FAINT);
    c[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = ImVec4(0, 0, 0, 0);       // popovers draw their own glass
    c[ImGuiCol_FrameBg] = ImVec4(1, 1, 1, 0.85f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(1, 1, 1, 0.95f);
    c[ImGuiCol_FrameBgActive] = ImVec4(1, 1, 1, 1.0f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(0.1f, 0.1f, 0.12f, 0.25f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.07f, 0.07f, 0.08f, 0.22f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.07f, 0.07f, 0.08f, 0.35f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.07f, 0.07f, 0.08f, 0.5f);
    c[ImGuiCol_NavHighlight] = ImVec4(0, 0, 0, 0);
}

}  // namespace theme
