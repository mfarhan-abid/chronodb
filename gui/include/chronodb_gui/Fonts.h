#pragma once
// Fonts — Inter, Oswald and Lucide icons from gui/assets/fonts (GUI-02, DESIGN_SPEC §3).
// Fonts are rasterised at size x framebuffer scale and drawn at the logical size, so text is sharp on Retina.
// Icons (Lucide, U+E000..U+E4FF) are merged into the Inter fonts: write them inside normal strings.

#include "imgui.h"

namespace fonts {

/// Every font the GUI uses. Sizes are logical pixels (DESIGN_SPEC §3).
struct Set {
    ImFont* ui;        // Inter Medium 14 + icons (default)
    ImFont* small;     // Inter Medium 12 + icons (labels)
    ImFont* regular;   // Inter Regular 14 (messages, narration)
    ImFont* semibold;  // Inter SemiBold 17 + icons (light card titles)
    ImFont* bold;      // Inter Bold 15
    ImFont* mono;      // Inter Regular 13 (seals, formulas)
    ImFont* num;       // Inter Medium 30 (top-bar numbers, tiles)
    ImFont* numL;      // Inter Medium 46
    ImFont* numXL;     // Inter Medium 72 (v10, 1.8x)
    ImFont* title;     // Oswald SemiBold 26 (card titles)
    ImFont* titleL;    // Oswald Bold 34 (key name, version names)
    ImFont* label;     // Oswald Medium 14 (section eyebrow "02 · TIME TRAVEL")
    ImFont* section;   // Oswald Bold 56 (section titles)
    ImFont* scene;     // Oswald Bold 76 (demo scene title)
    ImFont* hero;      // Oswald Bold 124, A-Z only (the CHRONODB wordmark)
    ImFont* iconL;     // Lucide 34 (shield on the integrity cards)
};

/// Loads every font from assetDir at the given framebuffer scale. False if a file is missing (ImGui default used).
bool load(const char* assetDir, float scale);
/// The loaded fonts. O(1).
const Set& get();

namespace icon {
constexpr const char* DATABASE         = "\xee\x82\xb1";  // U+E0B1
constexpr const char* CLOCK            = "\xee\x82\x8b";  // U+E08B
constexpr const char* NETWORK          = "\xee\x84\xa9";  // U+E129
constexpr const char* SHIELD_CHECK     = "\xee\x87\xbf";  // U+E1FF
constexpr const char* PLAY             = "\xee\x85\x80";  // U+E140
constexpr const char* PAUSE            = "\xee\x84\xb2";  // U+E132
constexpr const char* SKIP_BACK        = "\xee\x85\xa3";  // U+E163
constexpr const char* SKIP_FORWARD     = "\xee\x85\xa4";  // U+E164
constexpr const char* UNDO             = "\xee\x8a\xa1";  // U+E2A1
constexpr const char* REDO             = "\xee\x8a\xa0";  // U+E2A0
constexpr const char* SEARCH           = "\xee\x85\x95";  // U+E155
constexpr const char* PLUS             = "\xee\x85\x81";  // U+E141
constexpr const char* MINUS            = "\xee\x84\xa0";  // U+E120
constexpr const char* PENCIL           = "\xee\x87\xb9";  // U+E1F9
constexpr const char* HISTORY          = "\xee\x87\xb5";  // U+E1F5
constexpr const char* TRASH            = "\xee\x86\x8e";  // U+E18E
constexpr const char* ARROW_LEFT_RIGHT = "\xee\x89\x8a";  // U+E24A
constexpr const char* LAYERS           = "\xee\x84\x84";  // U+E104
constexpr const char* DICES            = "\xee\x8b\x85";  // U+E2C5
constexpr const char* X                = "\xee\x86\xb2";  // U+E1B2
constexpr const char* CHECK            = "\xee\x81\xb0";  // U+E070
constexpr const char* HASH             = "\xee\x83\xb2";  // U+E0F2
constexpr const char* SLIDERS          = "\xee\x8a\x9a";  // U+E29A
constexpr const char* LAYOUT_GRID      = "\xee\x84\x85";  // U+E105
constexpr const char* ARROW_RIGHT      = "\xee\x81\x8d";  // U+E04D
constexpr const char* LINK             = "\xee\x84\x88";  // U+E108
constexpr const char* ZAP              = "\xee\x86\xb4";  // U+E1B4
constexpr const char* TAG              = "\xee\x86\x83";  // U+E183
constexpr const char* CHEVRON_RIGHT    = "\xee\x81\xb3";  // U+E073
constexpr const char* CALENDAR         = "\xee\x81\xa7";  // U+E067
constexpr const char* USER             = "\xee\x86\x9f";  // U+E19F
constexpr const char* EXPAND           = "\xee\x88\x9a";  // U+E21A
constexpr const char* MAXIMIZE         = "\xee\x84\x96";  // U+E116
}  // namespace icon

}  // namespace fonts
