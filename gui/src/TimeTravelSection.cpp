#include "chronodb_gui/Sections.h"

#include <cstdio>

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-04: Time Travel (DESIGN_SPEC §7.3), driver Shivam.
//   Viewing vN     -> db.range over every key at the selected version (RANGE)
//   Jump to a time -> db.resolve("@\"YYYY-MM-DD HH:MM\"") (VersionTable::atOrBefore, binary search); the dot strip
//                     replays the same upper-bound search over the version times to show which versions were probed
//   What changed   -> db.diff(refA, refB)
//   Key timeline   -> db.history / db.blame / db.rollback

namespace gui {

namespace {

struct Rect {
    ImVec2 a, b;
};

std::string hhmm(long long t) {
    if (t == 0) return "--:--";
    const std::string s = Clock::format(t);
    return s.size() >= 16 ? s.substr(11, 5) : s;
}

std::string withoutSubject(const std::string& key) {
    return key.substr(0, key.find(':'));
}

// The midpoints an upper-bound binary search over v1..vH visits for time t (same rule as VersionTable::atOrBefore).
// Read-only replay for the picture; the answer shown always comes from db.resolve.
void probes(const VersionTable& vt, long long t, DynamicArray<int>& out) {
    int lo = 1, hi = vt.head();
    while (lo <= hi) {
        const int mid = lo + (hi - lo) / 2;
        out.push_back(mid);
        if (vt.info(mid).time <= t) lo = mid + 1;
        else hi = mid - 1;
    }
}

// Runs a time jump: resolves the time through the facade, records the probes, selects the version found.
void jump(App& app, const std::string& when, bool select = true) {
    TimeTravelState& st = app.timeTravel;
    st.probes.clear();
    int v = -1;
    const Status s = app.db->resolve("@\"" + when + "\"", v);
    if (!s.ok) {
        app.toast(s.message, false);
        st.lastResult = -1;
        return;
    }
    long long t = 0;
    Clock::parse(when, t);
    probes(app.db->versions(), t, st.probes);
    st.lastResult = v;
    st.steps = static_cast<int>(st.probes.size());
    if (select) app.selectedVersion = v == app.db->versions().head() ? -1 : v;
}

std::string dayOf(const App& app) {
    const VersionTable& vt = app.db->versions();
    const long long t = vt.head() >= 1 ? vt.info(1).time : 0;
    const std::string s = t == 0 ? "" : Clock::format(t);
    return s.size() >= 10 ? s.substr(0, 10) : "2026-11-20";
}

int firstTagged(const App& app) {
    const HashTable& tags = app.db->tags();
    int best = -1;
    for (std::size_t b = 0; b < tags.bucketCount(); ++b) {
        DynamicArray<std::string> names;
        tags.bucketKeys(b, names);
        for (std::size_t i = 0; i < names.size(); ++i) {
            std::string v;
            if (tags.get(names[i], v)) {
                const int n = std::stoi(v);
                if (best < 0 || n < best) best = n;
            }
        }
    }
    return best;
}

std::string tagOf(const App& app, int version) {
    const HashTable& tags = app.db->tags();
    for (std::size_t b = 0; b < tags.bucketCount(); ++b) {
        DynamicArray<std::string> names;
        tags.bucketKeys(b, names);
        for (std::size_t i = 0; i < names.size(); ++i) {
            std::string v;
            if (tags.get(names[i], v) && v == std::to_string(version)) return names[i];
        }
    }
    return "";
}

// A popover listing versions; returns the picked version or -1.
int versionPicker(App& app, const char* id, ImVec2 anchor) {
    const fonts::Set& f = fonts::get();
    int picked = -1;
    if (ui::beginPopover(id, anchor, ImVec2(260, 320))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        ui::text(pd, f.semibold, 17.0f, ImGui::GetCursorScreenPos(), theme::TEXT, "Pick a version");
        ImGui::Dummy(ImVec2(0, 30));
        ImGui::BeginChild("pick", ImVec2(224, 250), false);
        ImDrawList* cd = ImGui::GetWindowDrawList();
        for (int v = app.db->versions().head(); v >= 0; --v) {
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::PushID(v);
            bool hov = false;
            if (ui::hit("v", p, ImVec2(p.x + 216, p.y + 34), &hov)) { picked = v; ImGui::CloseCurrentPopup(); }
            cd->AddRectFilled(p, ImVec2(p.x + 216, p.y + 34), theme::rgba(18, 18, 20, hov ? 0.08f : 0.03f), 12);
            ui::text(cd, f.bold, 14.0f, ImVec2(p.x + 10, p.y + 9), theme::TEXT, "v" + std::to_string(v));
            ui::text(cd, f.ui, 13.0f, ImVec2(p.x + 50, p.y + 10), theme::MUTED,
                     ui::ellipsize(f.ui, 13.0f, app.db->versions().info(v).author, 160));
            ImGui::PopID();
            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 38));
        }
        ImGui::Dummy(ImVec2(0, 2));
        ImGui::EndChild();
        ui::endPopover();
    }
    return picked;
}

// ---------------------------------------------------------------- Viewing vN
void viewingCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    app.mark("viewing", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const int v = app.view();
    const VersionInfo& vi = app.db->versions().info(v);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 30), theme::TEXT, "Viewing");
    ui::text(dl, f.titleL, 32.0f, ImVec2(x + 80, r.a.y + 20), theme::INK, "V" + std::to_string(v));
    const std::string tag = tagOf(app, v);
    if (!tag.empty()) {
        const float tx = x + 80 + ui::textWidth(f.titleL, 32.0f, "V" + std::to_string(v)) + 14.0f;
        const std::string label = std::string(fonts::icon::TAG) + "  " + tag;
        dl->AddRectFilled(ImVec2(tx, r.a.y + 24), ImVec2(tx + ui::textWidth(f.ui, 14.0f, label) + 26, r.a.y + 56),
                          theme::rgba(255, 255, 255, 0.7f), 16.0f);
        ui::text(dl, f.ui, 14.0f, ImVec2(tx + 13, r.a.y + 32), theme::TEXT, label);
    }
    ui::text(dl, f.ui, 13.0f, ImVec2(right, r.a.y + 32), theme::MUTED, vi.author + " \xC2\xB7 " + hhmm(vi.time), 1.0f);

    DynamicArray<KeyValue> rows;
    app.db->range("", "\x7f", "v" + std::to_string(v), rows);
    const float gy = r.a.y + 78.0f;
    const float tileH = (r.b.y - 22.0f - gy - 12.0f) * 0.5f;
    const int cols = 4;
    const float tileW = (right - x - 12.0f * (cols - 1)) / cols;
    if (rows.empty()) {
        ui::text(dl, f.regular, 15.0f, ImVec2(x, gy + 20), theme::MUTED, "v" + std::to_string(v) + " is empty: no live keys at this version.");
        return;
    }
    const std::size_t capacity = static_cast<std::size_t>(cols * 2);
    const std::size_t showN = rows.size() > capacity ? capacity - 1 : rows.size();
    for (std::size_t i = 0; i < showN; ++i) {
        const float tx = x + (tileW + 12.0f) * static_cast<float>(i % cols);
        const float ty = gy + (tileH + 12.0f) * static_cast<float>(i / cols);
        const ImVec2 a(tx, ty), b(tx + tileW, ty + tileH);
        const bool sel = rows[i].key == app.selectedKey;
        ImGui::PushID(static_cast<int>(i));
        bool hov = false;
        if (ui::hit("tile", a, b, &hov)) app.selectedKey = rows[i].key;
        ImGui::PopID();
        const float lift = hov ? 2.0f : 0.0f;
        glass::panel(dl, ImVec2(a.x, a.y - lift), ImVec2(b.x, b.y - lift), sel ? glass::Style::Dark : glass::Style::Strong, theme::R_TILE, 1.0f, sel);
        ui::text(dl, f.ui, 13.0f, ImVec2(a.x + 16, a.y + 16 - lift), sel ? theme::ON_DARK_MUTED : theme::MUTED,
                 ui::ellipsize(f.ui, 13.0f, rows[i].key, tileW - 30));
        ui::text(dl, f.num, 30.0f, ImVec2(a.x + 16, a.y + 38 - lift), sel ? theme::ON_DARK : theme::INK,
                 ui::ellipsize(f.num, 30.0f, rows[i].value, tileW - 30));
    }
    if (rows.size() > capacity) {
        const float tx = x + (tileW + 12.0f) * 3, ty = gy + tileH + 12.0f;
        glass::panel(dl, ImVec2(tx, ty), ImVec2(tx + tileW, ty + tileH), glass::Style::Strong, theme::R_TILE, 1.0f, false);
        ui::text(dl, f.num, 30.0f, ImVec2(tx + tileW * 0.5f, ty + tileH * 0.5f - 22), theme::INK, "+" + std::to_string(rows.size() - showN), 0.5f);
        ui::text(dl, f.ui, 13.0f, ImVec2(tx + tileW * 0.5f, ty + tileH * 0.5f + 14), theme::MUTED, "more keys", 0.5f);
    }
}

// ---------------------------------------------------------------- Jump to a time
void jumpCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    TimeTravelState& st = app.timeTravel;
    app.mark("jump", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Dark, theme::R_CARD);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    ui::text(dl, f.title, 27.0f, ImVec2(x, r.a.y + 22), theme::ON_DARK, "JUMP TO A TIME");
    if (ui::roundButton("cal", ImVec2(right - 14, r.a.y + 40), 36, fonts::icon::CALENDAR, ui::Tone::OnDark)) ui::openPopover("time_pop");

    const VersionTable& vt = app.db->versions();
    const int head = vt.head();
    const std::string day = dayOf(app);
    std::string chips[4];
    if (head >= 1) {
        const std::string first = hhmm(vt.info(1).time);
        chips[0] = first.substr(0, 3) + "00";
        chips[1] = first.substr(0, 3) + "05";
    } else {
        chips[0] = "09:00";
        chips[1] = "09:05";
    }
    chips[2] = "18:00";
    chips[3] = "23:59";
    if (!st.autoJumped && head >= 1) {
        st.autoJumped = true;
        jump(app, day + " " + chips[st.jumpChoice >= 0 && st.jumpChoice < 4 ? st.jumpChoice : 2], false);
    }
    float cx = x;
    for (int i = 0; i < 4; ++i) {
        ImGui::PushID(i);
        if (ui::chip("time", ImVec2(cx, r.a.y + 72), chips[i], st.jumpChoice == i, true, 36.0f)) {
            st.jumpChoice = i;
            jump(app, day + " " + chips[i]);
        }
        ImGui::PopID();
        cx += ui::textWidth(f.ui, 14.0f, chips[i]) + 40.0f;
    }

    // Binary-search strip: one segment per version (grouped when there are many); probed = grey, found = white.
    const int segments = head < 1 ? 11 : (head > 24 ? 24 : head);
    const float sy = r.a.y + 128.0f;
    const float segW = (right - x) / segments;
    for (int s = 0; s < segments; ++s) {
        const int vFrom = head < 1 ? 0 : 1 + s * head / segments;
        const int vTo = head < 1 ? -1 : (s + 1) * head / segments;
        bool probed = false, found = false;
        for (std::size_t i = 0; i < st.probes.size(); ++i) if (st.probes[i] >= vFrom && st.probes[i] <= vTo) probed = true;
        if (st.lastResult >= vFrom && st.lastResult <= vTo) found = true;
        const ImU32 c = found ? theme::WHITE : (probed ? theme::rgba(255, 255, 255, 0.55f) : theme::rgba(255, 255, 255, 0.16f));
        dl->AddRectFilled(ImVec2(x + s * segW + 2, sy), ImVec2(x + (s + 1) * segW - 4, sy + 9), c, 5.0f);
    }
    ui::text(dl, f.ui, 13.0f, ImVec2(x, sy + 22), theme::ON_DARK_MUTED, "v1");
    ui::text(dl, f.ui, 13.0f, ImVec2(right, sy + 22), theme::ON_DARK_MUTED, "v" + std::to_string(head < 1 ? 1 : head), 1.0f);
    if (!st.probes.empty()) {
        std::string path = "mid";
        for (std::size_t i = 0; i < st.probes.size(); ++i) path += " \xE2\x86\x92 v" + std::to_string(st.probes[i]);
        ui::text(dl, f.ui, 13.0f, ImVec2((x + right) * 0.5f, sy + 22), theme::ON_DARK_MUTED, ui::ellipsize(f.ui, 13.0f, path, right - x - 80), 0.5f);
    }

    // Result.
    const float ry = r.b.y - 96.0f;
    if (st.lastResult >= 0) {
        const std::string big = "v" + std::to_string(st.lastResult);
        ui::text(dl, f.numXL, 72.0f, ImVec2(x - 2, ry), theme::ON_DARK, big);
        const float bx = x + ui::textWidth(f.numXL, 72.0f, big) + 16.0f;
        ui::text(dl, f.ui, 14.0f, ImVec2(bx, ry + 30), theme::ON_DARK_MUTED, "latest version at " + (st.jumpChoice >= 0 && st.jumpChoice < 4 ? chips[st.jumpChoice] : std::string(st.customTime)));
        ui::text(dl, f.ui, 14.0f, ImVec2(bx, ry + 50), theme::ON_DARK_MUTED,
                 "found in " + std::to_string(st.steps) + (st.steps == 1 ? " step" : " steps") + " \xC2\xB7 binary search");
    } else {
        ui::text(dl, f.regular, 15.0f, ImVec2(x, ry + 30), theme::ON_DARK_MUTED,
                 head < 1 ? "No versions yet." : "Pick a time: the version that was current then is found by binary search.");
    }

    if (ui::beginPopover("time_pop", ImVec2(right - 260, r.a.y + 64), ImVec2(280, 160))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ui::text(pd, f.semibold, 17.0f, p, theme::TEXT, "Any time");
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 32));
        ImGui::SetNextItemWidth(244);
        ImGui::InputTextWithHint("##when", "YYYY-MM-DD HH:MM", st.customTime, sizeof st.customTime);
        if (ui::pill("go", ImVec2(p.x, p.y + 82), "Jump", ui::Tone::Ink, true, 244)) {
            st.jumpChoice = -1;
            jump(app, st.customTime);
            ImGui::CloseCurrentPopup();
        }
        ui::endPopover();
    }
}

// ---------------------------------------------------------------- What changed
void changesCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    TimeTravelState& st = app.timeTravel;
    app.mark("changes", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    const int head = app.db->versions().head();
    int to = st.compareTo >= 0 && st.compareTo <= head ? st.compareTo : app.view();
    int from = st.compareFrom >= 0 && st.compareFrom <= head ? st.compareFrom : -1;
    if (from < 0) {
        const int tagged = firstTagged(app);
        from = tagged >= 0 && tagged < to ? tagged : (to > 0 ? to - 1 : 0);
    }
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 30), theme::TEXT, "What changed");
    const std::string toLabel = "v" + std::to_string(to), fromLabel = "v" + std::to_string(from);
    const float toW = ui::textWidth(f.ui, 14.0f, toLabel) + 30.0f, fromW = ui::textWidth(f.ui, 14.0f, fromLabel) + 30.0f;
    const ImVec2 toPos(right - toW, r.a.y + 24), fromPos(right - toW - 34 - fromW, r.a.y + 24);
    if (ui::chip("from", fromPos, fromLabel, true, false, 36.0f)) ui::openPopover("pick_from");
    ui::text(dl, f.ui, 15.0f, ImVec2(right - toW - 17, r.a.y + 32), theme::MUTED, "\xE2\x86\x92", 0.5f);
    if (ui::chip("to", toPos, toLabel, true, false, 36.0f)) ui::openPopover("pick_to");
    const int pf = versionPicker(app, "pick_from", ImVec2(fromPos.x - 100, fromPos.y + 44));
    if (pf >= 0) st.compareFrom = pf;
    const int pt = versionPicker(app, "pick_to", ImVec2(toPos.x - 100, toPos.y + 44));
    if (pt >= 0) st.compareTo = pt;

    DynamicArray<Change> changes;
    DiffStats stats{0, 0, 0, 0, 0};
    app.db->diff(fromLabel, toLabel, changes, stats);
    float y = r.a.y + 78.0f;
    const float rowH = 44.0f;
    const std::size_t room = static_cast<std::size_t>((r.b.y - 20.0f - y) / (rowH + 8.0f));
    if (changes.empty()) {
        ui::text(dl, f.regular, 15.0f, ImVec2(x, y + 10), theme::MUTED, "No differences between " + fromLabel + " and " + toLabel + ".");
    }
    for (std::size_t i = 0; i < changes.size() && i < room; ++i) {
        const Change& c = changes[i];
        if (i + 1 == room && changes.size() > room) {
            ui::text(dl, f.ui, 14.0f, ImVec2(x + 14, y + 13), theme::MUTED, "+ " + std::to_string(changes.size() - i) + " more changes");
            break;
        }
        glass::panel(dl, ImVec2(x, y), ImVec2(right, y + rowH), glass::Style::Strong, 16.0f, 1.0f, false);
        const char* kind = c.kind == Change::ADDED ? "added" : (c.kind == Change::REMOVED ? "removed" : "changed");
        const ui::TagKind tk = c.kind == Change::ADDED ? ui::TagKind::Added : (c.kind == Change::REMOVED ? ui::TagKind::Removed : ui::TagKind::Changed);
        ui::tag(dl, ImVec2(x + 14, y + 10), kind, tk);
        ui::text(dl, f.semibold, 16.0f, ImVec2(x + 108, y + 12), theme::TEXT, ui::ellipsize(f.semibold, 16.0f, withoutSubject(c.key), right - x - 260));
        const std::string val = c.kind == Change::CHANGED ? c.oldValue + " \xE2\x86\x92 " + c.newValue : (c.kind == Change::ADDED ? c.newValue : c.oldValue);
        ui::text(dl, f.ui, 15.0f, ImVec2(right - 16, y + 13), theme::MUTED, ui::ellipsize(f.ui, 15.0f, val, 150), 1.0f);
        y += rowH + 8.0f;
    }
}

// ---------------------------------------------------------------- Key timeline
void timelineCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    app.mark("timeline", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 30), theme::TEXT, "Key timeline");
    const std::string& key = app.selectedKey;
    if (key.empty()) {
        ui::text(dl, f.regular, 15.0f, ImVec2(x, r.a.y + 90), theme::MUTED, "Select a key (search, or click a tile) to see its timeline.");
        return;
    }
    const std::string chipLabel = withoutSubject(key);
    ui::chip("keychip", ImVec2(right - ui::textWidth(f.ui, 14.0f, chipLabel) - 30, r.a.y + 24), chipLabel, true, false, 36.0f);

    DynamicArray<ChangeEvent> events;
    app.db->history(key, events);
    const std::size_t first = events.size() > 4 ? events.size() - 4 : 0;
    const std::size_t count = events.size() - first;
    const float ly = r.a.y + 100.0f;
    const float span = right - x - 80.0f;
    for (std::size_t i = 0; i < count; ++i) {
        const ChangeEvent& e = events[first + i];
        const float cx = x + 40.0f + (count == 1 ? span * 0.5f : span * static_cast<float>(i) / static_cast<float>(count - 1));
        if (i + 1 < count) {
            const float nx = x + 40.0f + span * static_cast<float>(i + 1) / static_cast<float>(count - 1);
            dl->AddLine(ImVec2(cx + 24, ly), ImVec2(nx - 24, ly), theme::rgba(18, 18, 20, 0.15f), 2.0f);
        }
        const bool last = i + 1 == count;
        if (e.deleted || e.cause == "UNDO" || e.cause == "REDO" || e.cause == "ROLLBACK") {
            for (int k = 0; k < 12; k += 2) {
                const float a0 = k * 3.14159265f / 6.0f, a1 = (k + 1) * 3.14159265f / 6.0f;
                dl->PathArcTo(ImVec2(cx, ly), 8.0f, a0, a1, 4);
                dl->PathStroke(theme::INK, 0, 1.6f);
            }
        } else {
            dl->AddCircleFilled(ImVec2(cx, ly), 8.0f, last ? theme::INK : theme::FAINT, 24);
        }
        ui::text(dl, f.num, 28.0f, ImVec2(cx, ly + 18), theme::INK, e.deleted ? "\xE2\x80\x94" : ui::ellipsize(f.num, 28.0f, e.value, 110), 0.5f);
        const VersionInfo& vi = app.db->versions().info(e.version);
        std::string who = e.cause == "SET" || e.cause == "COMMIT" || e.cause == "DEL" ? vi.author : (e.cause == "UNDO" ? std::string("undo") : (e.cause == "REDO" ? std::string("redo") : std::string("rollback")));
        ui::text(dl, f.ui, 13.0f, ImVec2(cx, ly + 56), theme::MUTED, "v" + std::to_string(e.version) + " \xC2\xB7 " + who, 0.5f);
    }
    if (events.empty()) ui::text(dl, f.regular, 15.0f, ImVec2(x, ly - 8), theme::MUTED, "This key was never changed.");

    const float by = r.b.y - 66.0f;
    if (ui::pill("tl_full", ImVec2(x, by), std::string(fonts::icon::HISTORY) + "  Full history", ui::Tone::Ink, false)) ui::openPopover("full_hist");
    const float fw = ui::pillWidth(std::string(fonts::icon::HISTORY) + "  Full history", false);
    if (ui::pill("tl_blame", ImVec2(x + fw + 10, by), std::string(fonts::icon::USER) + "  Blame", ui::Tone::Light, false)) {
        ChangeEvent ev{0, "", false, ""};
        VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
        const Status s = app.db->blame(key, ev, info);
        if (s.ok) app.toast("v" + std::to_string(ev.version) + " by " + info.author + " at " + hhmm(info.time) + ": \"" + info.message + "\"");
        else app.report(s);
    }
    if (!events.empty()) {
        const int target = events.back().version - 1 >= 0 ? events.back().version - 1 : 0;
        const std::string label = "Restore v" + std::to_string(target);
        if (ui::pill("tl_restore", ImVec2(right - ui::pillWidth(label, false), by), label, ui::Tone::Light, false)) {
            app.report(app.db->rollback("v" + std::to_string(target)));
            app.selectedVersion = -1;
        }
    }
    if (ui::beginPopover("full_hist", ImVec2(x, by - 330), ImVec2(360, 320))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        ui::text(pd, f.semibold, 17.0f, ImGui::GetCursorScreenPos(), theme::TEXT, ui::ellipsize(f.semibold, 17.0f, "History of " + key, 320));
        ImGui::Dummy(ImVec2(0, 30));
        ImGui::BeginChild("hist", ImVec2(324, 250), false);
        ImDrawList* cd = ImGui::GetWindowDrawList();
        for (std::size_t i = events.size(); i > 0; --i) {
            const ChangeEvent& e = events[i - 1];
            const ImVec2 p = ImGui::GetCursorScreenPos();
            cd->AddRectFilled(p, ImVec2(p.x + 316, p.y + 34), theme::rgba(18, 18, 20, 0.04f), 12);
            ui::text(cd, f.bold, 14.0f, ImVec2(p.x + 10, p.y + 9), theme::TEXT, "v" + std::to_string(e.version));
            ui::text(cd, f.ui, 13.0f, ImVec2(p.x + 56, p.y + 10), theme::TEXT, e.deleted ? "(deleted)" : ui::ellipsize(f.ui, 13.0f, e.value, 120));
            ui::text(cd, f.ui, 13.0f, ImVec2(p.x + 306, p.y + 10), theme::MUTED,
                     app.db->versions().info(e.version).author + " \xC2\xB7 " + e.cause, 1.0f);
            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 38));
        }
        ImGui::Dummy(ImVec2(0, 2));
        ImGui::EndChild();
        ui::endPopover();
    }
}

}  // namespace

void timeJump(App& app, const std::string& when, bool select) {
    jump(app, when, select);
}

float drawTimeTravel(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float head = sectionHeader(app, origin, width, "02 \xC2\xB7 TIME TRAVEL", "EVERY VERSION, ANY TIME");
    // Header buttons: "Jump to a time" opens the custom-time popover, "Compare" the version pickers.
    const std::string jumpLabel = std::string(fonts::icon::CALENDAR) + "  Jump to a time";
    const std::string cmpLabel = std::string(fonts::icon::ARROW_LEFT_RIGHT) + "  Compare";
    const float cmpW = ui::pillWidth(cmpLabel), jumpW = ui::pillWidth(jumpLabel);
    if (ui::pill("hdr_cmp", ImVec2(origin.x + width - cmpW, origin.y + 34), cmpLabel, ui::Tone::Ink)) ui::openPopover("pick_from_hdr");
    if (ui::pill("hdr_jump", ImVec2(origin.x + width - cmpW - 12 - jumpW, origin.y + 34), jumpLabel, ui::Tone::Light)) {
        ImGui::PushID("jumpcard");
        ui::openPopover("time_pop");
        ImGui::PopID();
    }
    const int pf = versionPicker(app, "pick_from_hdr", ImVec2(origin.x + width - 280, origin.y + 86));
    if (pf >= 0) {
        app.timeTravel.compareFrom = pf;
        app.toast("comparing v" + std::to_string(pf) + " with the selected version");
    }

    const float G = theme::GAP;
    const float y0 = origin.y + head;
    const float rowA = 296.0f, rowB = 290.0f;
    int order = 0;
    auto place = [&](const char* id, const Rect& r, void (*draw)(App&, ImDrawList*, const Rect&)) {
        ImGui::PushID(id);
        motion::beginReveal(dl, ImGui::GetID("card"), r.a, r.b, app.viewTop, app.viewBottom, order++);
        draw(app, dl, r);
        motion::endReveal(dl);
        ImGui::PopID();
    };
    if (app.narrow) {
        float y = y0;
        place("viewing", Rect{ImVec2(origin.x, y), ImVec2(origin.x + width, y + rowA)}, viewingCard); y += rowA + G;
        place("jumpcard", Rect{ImVec2(origin.x, y), ImVec2(origin.x + width, y + rowA)}, jumpCard); y += rowA + G;
        place("changes", Rect{ImVec2(origin.x, y), ImVec2(origin.x + width, y + rowB)}, changesCard); y += rowB + G;
        place("timeline", Rect{ImVec2(origin.x, y), ImVec2(origin.x + width, y + rowB)}, timelineCard); y += rowB;
        return y - origin.y;
    }
    const float leftW = (width - G) * 0.607f;
    const float rx = origin.x + leftW + G;
    place("viewing", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + leftW, y0 + rowA)}, viewingCard);
    place("jumpcard", Rect{ImVec2(rx, y0), ImVec2(origin.x + width, y0 + rowA)}, jumpCard);
    const float y1 = y0 + rowA + G;
    place("changes", Rect{ImVec2(origin.x, y1), ImVec2(origin.x + leftW, y1 + rowB)}, changesCard);
    place("timeline", Rect{ImVec2(rx, y1), ImVec2(origin.x + width, y1 + rowB)}, timelineCard);
    return head + rowA + G + rowB;
}

}  // namespace gui
