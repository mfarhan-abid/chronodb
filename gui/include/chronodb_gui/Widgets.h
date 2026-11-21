#pragma once
// Widgets — the small controls of the design (GUI-02). Each clickable widget returns true on the frame it is clicked
// and lifts 2 px on hover. All of them draw into the current window's draw list at screen coordinates.

#include <string>

#include "imgui.h"

namespace ui {

enum class Tone { Ink, Light, Ghost, OnDark };   // black pill, white pill, transparent outline, translucent on dark

/// Text helpers: draw `text` with font/size at pos; align 0 = left, 0.5 = centre, 1 = right of pos.x. O(len).
float textWidth(ImFont* font, float size, const std::string& text);
void text(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 colour, const std::string& text, float align = 0.0f);
/// Text with extra letter spacing (tracking) in pixels, e.g. the hero tagline. O(len).
void spacedText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 colour, const std::string& text,
                float tracking, float align = 0.0f);
/// Shortens text with "…" so it fits maxWidth. O(len²) worst case, short strings only.
std::string ellipsize(ImFont* font, float size, const std::string& text, float maxWidth);

/// Pill button at pos (top-left); width 0 = fit the label. Returns true when clicked.
bool pill(const char* id, ImVec2 pos, const std::string& label, Tone tone, bool large = true, float width = 0.0f,
          bool disabled = false);
/// Width a pill would take. O(len).
float pillWidth(const std::string& label, bool large = true);
/// Round icon button centred at c. Returns true when clicked.
bool roundButton(const char* id, ImVec2 c, float diameter, const char* icon, Tone tone, bool disabled = false);
/// Small rounded chip (selectable). Returns true when clicked.
bool chip(const char* id, ImVec2 pos, const std::string& label, bool selected, bool onDark = false, float height = 32.0f);
/// Segmented control inside rect; `selected` is updated on click. Returns true when the selection changed.
bool segmented(const char* id, ImVec2 min, ImVec2 max, const char* const* labels, int count, int& selected, bool onDark);
/// Status tags without colour: added = solid white, changed = grey outline, removed = dashed outline. O(1).
enum class TagKind { Added, Changed, Removed, Neutral, Forged };
void tag(ImDrawList* dl, ImVec2 pos, const std::string& label, TagKind kind, bool onDark = false);
/// Round avatar with initials. O(1).
void avatar(ImDrawList* dl, ImVec2 c, float diameter, const std::string& initials, bool light);
/// Progress track with gradient fill (0..1); onDark selects the white->grey gradient. O(1).
void progress(ImDrawList* dl, ImVec2 min, ImVec2 max, float fraction, bool onDark);
/// Tile with a label on top, big value and a grey gradient fill rising from the bottom. O(1).
void tile(ImDrawList* dl, ImVec2 min, ImVec2 max, const std::string& label, const std::string& value, float fill);
/// Stepper "− value +". Returns true when value changed.
bool stepper(const char* id, ImVec2 pos, int& value, int lo, int hi);
/// Invisible hit area; true when clicked. hovered receives the hover state.
bool hit(const char* id, ImVec2 min, ImVec2 max, bool* hovered = nullptr);
/// Dashed rounded outline. O(perimeter / dash).
void dashedRect(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 colour, float rounding, float dash = 4.0f);

/// Glass popover anchored under `anchor`; returns true while open (call endPopover). Uses ImGui popups.
void openPopover(const char* id);
bool beginPopover(const char* id, ImVec2 anchor, ImVec2 size, bool dark = false);
void endPopover();

}  // namespace ui
