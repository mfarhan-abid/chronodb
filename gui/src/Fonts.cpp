#include "chronodb_gui/Fonts.h"

#include <string>

// GUI-02 (DESIGN_SPEC §3). Every font is rasterised at size x scale (Retina) and drawn at its logical size.

namespace fonts {

namespace {

Set loaded{};

const ImWchar TEXT_RANGES[] = {0x0020, 0x00FF, 0x2000, 0x206F, 0x2190, 0x21FF, 0x2200, 0x22FF, 0};
const ImWchar ICON_RANGES[] = {0xE000, 0xE4FF, 0};
const ImWchar HERO_RANGES[] = {0x0020, 0x0020, 0x0041, 0x005A, 0};

ImFont* add(const std::string& dir, const char* file, float size, float scale, const ImWchar* ranges, bool icons) {
    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 1;
    ImFont* font = io.Fonts->AddFontFromFileTTF((dir + "/fonts/" + file).c_str(), size * scale, &cfg, ranges);
    if (font == nullptr) return nullptr;
    if (icons) {
        ImFontConfig merge;
        merge.MergeMode = true;
        merge.PixelSnapH = true;
        merge.GlyphMinAdvanceX = size * 1.15f * scale;
        merge.GlyphOffset = ImVec2(0, 0.12f * size * scale);
        io.Fonts->AddFontFromFileTTF((dir + "/fonts/lucide.ttf").c_str(), size * 1.12f * scale, &merge, ICON_RANGES);
    }
    return font;
}

}  // namespace

bool load(const char* assetDir, float scale) {
    const std::string dir = assetDir;
    Set s{};
    s.ui = add(dir, "Inter-Medium.ttf", 14, scale, TEXT_RANGES, true);
    s.small = add(dir, "Inter-Medium.ttf", 12, scale, TEXT_RANGES, true);
    s.regular = add(dir, "Inter-Regular.ttf", 14, scale, TEXT_RANGES, false);
    s.semibold = add(dir, "Inter-SemiBold.ttf", 17, scale, TEXT_RANGES, true);
    s.bold = add(dir, "Inter-Bold.ttf", 15, scale, TEXT_RANGES, false);
    s.mono = add(dir, "Inter-Regular.ttf", 13, scale, TEXT_RANGES, false);
    s.num = add(dir, "Inter-Medium.ttf", 30, scale, TEXT_RANGES, false);
    s.numL = add(dir, "Inter-Medium.ttf", 46, scale, TEXT_RANGES, false);
    s.numXL = add(dir, "Inter-Medium.ttf", 72, scale, TEXT_RANGES, false);
    s.title = add(dir, "Oswald-SemiBold.ttf", 26, scale, TEXT_RANGES, false);
    s.titleL = add(dir, "Oswald-Bold.ttf", 34, scale, TEXT_RANGES, false);
    s.label = add(dir, "Oswald-Medium.ttf", 14, scale, TEXT_RANGES, false);
    s.section = add(dir, "Oswald-Bold.ttf", 56, scale, TEXT_RANGES, false);
    s.scene = add(dir, "Oswald-Bold.ttf", 76, scale, TEXT_RANGES, false);
    s.hero = add(dir, "Oswald-Bold.ttf", 124, scale, HERO_RANGES, false);
    s.iconL = add(dir, "lucide.ttf", 34, scale, ICON_RANGES, false);
    const bool ok = s.ui && s.small && s.regular && s.semibold && s.bold && s.mono && s.num && s.numL && s.numXL &&
                    s.title && s.titleL && s.label && s.section && s.scene && s.hero && s.iconL;
    if (!ok) {                                       // missing files: fall back to ImGui's built-in font everywhere
        ImFont* fallback = ImGui::GetIO().Fonts->AddFontDefault();
        ImFont** all[] = {&s.ui, &s.small, &s.regular, &s.semibold, &s.bold, &s.mono, &s.num, &s.numL, &s.numXL,
                          &s.title, &s.titleL, &s.label, &s.section, &s.scene, &s.hero, &s.iconL};
        for (ImFont** f : all) if (*f == nullptr) *f = fallback;
    }
    ImGui::GetIO().FontDefault = s.ui;
    loaded = s;
    return ok;
}

const Set& get() {
    return loaded;
}

}  // namespace fonts
