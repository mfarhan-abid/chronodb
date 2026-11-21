#include "chronodb_gui/Motion.h"

#include "chronodb/DynamicArray.h"

// GUI-02 (DESIGN_SPEC §6). Per-id animation state in our own DynamicArray; a page has well under 300 animated items,
// so a linear search per lookup is fine.

namespace motion {

namespace {

struct Entry {
    ImGuiID id;
    double start;     // reveal: first visible time + delay (-1 = not seen yet); tweens: start of the current tween
    float from, to;
};

DynamicArray<Entry> entries;
double frameTime = 0.0;
bool instantMode = false;

struct RevealFrame {
    int vtxStart;
    float alpha, dy, scale;
    ImVec2 centre;
    bool active;
};
RevealFrame revealStack[8];
int revealDepth = 0;

Entry& entry(ImGuiID id, float initial, bool* created) {
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].id == id) {
            if (created) *created = false;
            return entries[i];
        }
    }
    entries.push_back(Entry{id, -1.0, initial, initial});
    if (created) *created = true;
    return entries.back();
}

float clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

}  // namespace

void beginFrame(double now) { frameTime = now; }
double now() { return frameTime; }

float easeOut(float t) {
    t = clamp01(t);
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

float easeInOut(float t) {
    t = clamp01(t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - (-2.0f * t + 2.0f) * (-2.0f * t + 2.0f) * (-2.0f * t + 2.0f) / 2.0f;
}

void beginReveal(ImDrawList* dl, ImGuiID id, ImVec2 min, ImVec2 max, float viewTop, float viewBottom, int order) {
    Entry& e = entry(id ^ 0x5EED5EEDu, 0.0f, nullptr);
    if (e.start < 0.0 && max.y > viewTop && min.y < viewBottom) e.start = frameTime + 0.11 * order;
    float p = 0.0f;
    if (instantMode) p = 1.0f;                                        // screenshots: no animation
    else if (e.start >= 0.0) p = clamp01(static_cast<float>((frameTime - e.start) / 1.0));   // 0.7 s in the spec, 30% calmer
    const float k = easeOut(p);
    RevealFrame& f = revealStack[revealDepth < 8 ? revealDepth : 7];
    f.vtxStart = dl->VtxBuffer.Size;
    f.alpha = k;
    f.dy = (1.0f - k) * 28.0f;
    f.scale = 0.985f + 0.015f * k;
    f.centre = ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    f.active = p < 1.0f;
    ++revealDepth;
}

void endReveal(ImDrawList* dl) {
    if (revealDepth == 0) return;
    --revealDepth;
    const RevealFrame& f = revealStack[revealDepth < 8 ? revealDepth : 7];
    if (!f.active) return;
    for (int i = f.vtxStart; i < dl->VtxBuffer.Size; ++i) {
        ImDrawVert& v = dl->VtxBuffer[i];
        v.pos.x = f.centre.x + (v.pos.x - f.centre.x) * f.scale;
        v.pos.y = f.centre.y + (v.pos.y - f.centre.y) * f.scale + f.dy;
        const ImU32 a = static_cast<ImU32>(((v.col >> IM_COL32_A_SHIFT) & 0xFF) * f.alpha);
        v.col = (v.col & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
    }
}

float countUp(ImGuiID id, float target) {
    if (instantMode) return target;
    bool created = false;
    Entry& e = entry(id, 0.0f, &created);
    if (created) { e.from = 0.0f; e.to = target; e.start = frameTime; }
    const float current = e.from + (e.to - e.from) * easeOut(static_cast<float>((frameTime - e.start) / 1.5));
    if (target != e.to) { e.from = current; e.to = target; e.start = frameTime; }
    return e.from + (e.to - e.from) * easeOut(static_cast<float>((frameTime - e.start) / 1.5));
}

float tween(ImGuiID id, float target, float seconds) {
    if (instantMode) return target;
    bool created = false;
    Entry& e = entry(id, 0.0f, &created);
    if (created) { e.from = 0.0f; e.to = target; e.start = frameTime; }
    const float current = e.from + (e.to - e.from) * easeOut(static_cast<float>((frameTime - e.start) / seconds));
    if (target != e.to) { e.from = current; e.to = target; e.start = frameTime; }
    return e.from + (e.to - e.from) * easeOut(static_cast<float>((frameTime - e.start) / seconds));
}

void reset() {
    entries.clear();
}

void setInstant(bool on) {
    instantMode = on;
}

}  // namespace motion
