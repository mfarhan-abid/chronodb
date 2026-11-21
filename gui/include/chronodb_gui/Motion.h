#pragma once
// Motion — easing, scroll reveal, count-up and tweens (GUI-02, DESIGN_SPEC §6).
// Animation state is kept per id in our own DynamicArray (no std containers).

#include "imgui.h"

namespace motion {

/// Call once per frame with the current time in seconds. O(1).
void beginFrame(double now);
/// Current frame time in seconds. O(1).
double now();
/// Ease-out cubic on t in [0,1]. O(1).
float easeOut(float t);
/// Ease-in-out cubic on t in [0,1]. O(1).
float easeInOut(float t);

/// Scroll reveal (§6): remembers the first frame the rect is visible, then animates over 0.7 s with a delay of
/// order x 0.08 s. Wrap the drawing of a card between beginReveal and endReveal: the vertices drawn in between are
/// faded, moved up from 28 px and scaled from 0.985. O(entries) lookup.
void beginReveal(ImDrawList* dl, ImGuiID id, ImVec2 min, ImVec2 max, float viewTop, float viewBottom, int order);
void endReveal(ImDrawList* dl);

/// Count-up (§6): value animates from its previous target to `target` over 1.1 s (from 0 on first use). O(entries).
float countUp(ImGuiID id, float target);
/// Generic tween towards `target` over `seconds` with ease-out (progress bars: 1 s). O(entries).
float tween(ImGuiID id, float target, float seconds);
/// Resets every animation (used when the window is resized a lot or for screenshots). O(1).
void reset();
/// Instant mode: reveals and tweens finish immediately (used for screenshots). O(1).
void setInstant(bool on);

}  // namespace motion
