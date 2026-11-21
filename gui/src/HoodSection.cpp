#include "chronodb_gui/Sections.h"

#include <cstdio>

#include "chronodb/PersistentAVL.h"
#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-05: Under the Hood (DESIGN_SPEC §7.4), driver Hamza.
//   Persistent AVL tree -> TreeView over versions().rootOf(v); new vs shared decided with PointerSet.
//   Try an insert       -> pavl::insert(sandboxPool, headRoot, key, value, head+1, &recorder) on the GUI's OWN NodePool,
//                          so the database is not changed; the recorded TraceEvents become the steps of the player.
//                          "Apply for real" then calls db.set.
//   Memory              -> live numbers from stats(); 1k / 10k / 100k from our measured chronodb_bench run.

namespace gui {

namespace {

struct Rect {
    ImVec2 a, b;
};

std::string rotationName(TraceEvent::Kind k) {
    switch (k) {
        case TraceEvent::ROTATE_LL: return "LL rotation";
        case TraceEvent::ROTATE_RR: return "RR rotation";
        case TraceEvent::ROTATE_LR: return "LR rotation";
        case TraceEvent::ROTATE_RL: return "RL rotation";
        default: return "no rotation";
    }
}

// Dry-runs an insert on the sandbox and reports which rotation (if any) it triggers. O(log n) sandbox nodes.
TraceEvent::Kind dryRun(App& app, const std::string& key, bool& update) {
    RecordingSink rec;
    const int head = app.db->versions().head();
    std::string ignored;
    update = pavl::get(app.rootOf(head), key, ignored);
    pavl::insert(*app.hood.sandbox, app.rootOf(head), key, "1", head + 1, &rec);
    for (std::size_t i = 0; i < rec.events.size(); ++i) {
        const TraceEvent::Kind k = rec.events[i].kind;
        if (k == TraceEvent::ROTATE_LL || k == TraceEvent::ROTATE_RR || k == TraceEvent::ROTATE_LR || k == TraceEvent::ROTATE_RL) return k;
    }
    return TraceEvent::DONE;
}

// Preset keys for the current head: one single rotation, one double rotation, one without rotation.
struct Presets {
    const ChronoDB* db = nullptr;     // the tour swaps databases, so the cache is per database
    int head = -2;
    std::string keys[3];
    std::string labels[3];
};
Presets presets;

void refreshPresets(App& app) {
    const int head = app.db->versions().head();
    if (presets.head == head && presets.db == app.db) return;
    presets.head = head;
    presets.db = app.db;
    std::string single, dbl, none;
    std::string singleLabel, dblLabel;
    for (int i = 1; i < 1000 && (single.empty() || dbl.empty() || none.empty()); i += 7) {
        char key[32];
        std::snprintf(key, sizeof key, "25k-%04d:DS", i);
        bool update = false;
        const TraceEvent::Kind k = dryRun(app, key, update);
        if (update) continue;
        if ((k == TraceEvent::ROTATE_LL || k == TraceEvent::ROTATE_RR) && single.empty()) { single = key; singleLabel = rotationName(k); }
        else if ((k == TraceEvent::ROTATE_LR || k == TraceEvent::ROTATE_RL) && dbl.empty()) { dbl = key; dblLabel = rotationName(k); }
        else if (k == TraceEvent::DONE && none.empty()) none = key;
    }
    presets.keys[0] = single.empty() ? "25k-0350:DS" : single;
    presets.labels[0] = single.empty() ? "needs more keys" : singleLabel;
    presets.keys[1] = none.empty() ? "25k-0999:DS" : none;
    presets.labels[1] = "no rotation";
    presets.keys[2] = dbl.empty() ? "25k-0700:DS" : dbl;
    presets.labels[2] = dbl.empty() ? "needs more keys" : dblLabel;
}

// Builds the step list from a recorded sandbox insert (see the file comment).
void preview(App& app, const std::string& key, const std::string& value) {
    HoodState& st = app.hood;
    RecordingSink rec;
    const int head = app.db->versions().head();
    const AVLNode* before = app.rootOf(head);
    const AVLNode* after = pavl::insert(*st.sandbox, before, key, value, head + 1, &rec);
    st.steps.clear();
    st.steps.push_back(HoodStep{"v" + std::to_string(head) + ": the tree before inserting " + TreeView::shortLabel(key), before, "", ""});
    int copies = 0;
    const AVLNode* shown = before;          // switches to the new tree at the rotation and stays there
    for (std::size_t i = 0; i < rec.events.size(); ++i) {
        const TraceEvent& e = rec.events[i];
        const std::string k = TreeView::shortLabel(e.key);
        switch (e.kind) {
            case TraceEvent::GO_LEFT: st.steps.push_back(HoodStep{"Compare with " + k + ": smaller, go left", shown, e.key, ""}); break;
            case TraceEvent::GO_RIGHT: st.steps.push_back(HoodStep{"Compare with " + k + ": larger, go right", shown, e.key, ""}); break;
            case TraceEvent::CREATE: st.steps.push_back(HoodStep{"Create leaf " + k + ": new node #" + std::to_string(++copies), shown, "", ""}); break;
            case TraceEvent::COPY: st.steps.push_back(HoodStep{"Copy " + k + " (new #" + std::to_string(++copies) + "): the old " + k + " is untouched", shown, e.key, ""}); break;
            case TraceEvent::IMBALANCE:
                st.steps.push_back(HoodStep{"Balance factor at " + k + " is " + (e.balance > 0 ? "+" : "") + std::to_string(e.balance) + ": too tall", shown, "", e.key});
                break;
            case TraceEvent::ROTATE_LL: case TraceEvent::ROTATE_RR: case TraceEvent::ROTATE_LR: case TraceEvent::ROTATE_RL:
                shown = after;
                st.steps.push_back(HoodStep{rotationName(e.kind) + ": " + std::to_string(e.nodesCreated) + " new nodes, old ones untouched", after, e.key, ""});
                break;
            case TraceEvent::DONE:
                st.steps.push_back(HoodStep{"v" + std::to_string(head + 1) + " would have " + std::to_string(e.nodesCreated) + " new nodes, " +
                                                std::to_string(e.shared) + " shared, height " + std::to_string(e.balance), after, "", ""});
                break;
            default: break;
        }
    }
    st.step = 0;
    st.playing = true;
    st.stepStarted = motion::now();
    st.pendingKey = key;
    st.pendingValue = value;
}

// ---------------------------------------------------------------- tree card
void treeCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    HoodState& st = app.hood;
    app.mark("hood_tree", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Dark, theme::R_CARD);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    const int v = app.view(), prev = v > 0 ? v - 1 : 0, head = app.db->versions().head();

    const AVLNode* root = app.rootOf(v);
    const AVLNode* compare = app.rootOf(prev);
    bool allNew = false;
    std::string chipText = "v" + std::to_string(prev) + " \xE2\x86\x92 v" + std::to_string(v);
    std::string ring, imbalance;
    const bool previewing = !st.steps.empty();
    if (previewing) {
        const HoodStep& s = st.steps[static_cast<std::size_t>(st.step)];
        root = s.root;
        compare = app.rootOf(head);
        ring = s.ring;
        imbalance = s.imbalance;
        chipText = "v" + std::to_string(head) + " + " + TreeView::shortLabel(st.pendingKey);
    } else if (st.compareMode == 0) {
        root = app.rootOf(prev);
        compare = nullptr;
        chipText = "v" + std::to_string(prev);
    } else if (st.compareMode == 2) {
        root = app.rootOf(head);
        compare = nullptr;
        chipText = "head \xC2\xB7 v" + std::to_string(head);
    }
    ui::text(dl, f.title, 27.0f, ImVec2(x, r.a.y + 26), theme::ON_DARK, "PERSISTENT AVL TREE");
    const float cx = x + ui::textWidth(f.title, 27.0f, "PERSISTENT AVL TREE") + 14.0f;
    dl->AddRectFilled(ImVec2(cx, r.a.y + 26), ImVec2(cx + ui::textWidth(f.ui, 14.0f, chipText) + 26, r.a.y + 58), theme::DARK_INSET, 16.0f);
    ui::text(dl, f.ui, 14.0f, ImVec2(cx + 13, r.a.y + 34), theme::ON_DARK, chipText);
    dl->AddCircleFilled(ImVec2(right - 116, r.a.y + 42), 6.0f, theme::WHITE, 16);
    ui::text(dl, f.ui, 14.0f, ImVec2(right - 104, r.a.y + 34), theme::ON_DARK_MUTED, "new");
    dl->AddCircle(ImVec2(right - 62, r.a.y + 42), 6.0f, theme::ON_DARK_MUTED, 16, 1.4f);
    ui::text(dl, f.ui, 14.0f, ImVec2(right - 50, r.a.y + 34), theme::ON_DARK_MUTED, "shared");

    TreeView::Options o;
    o.dark = true;
    o.nodeDiameter = 58.0f;
    o.compareWith = compare;
    o.allNew = allNew;
    o.ringKey = ring;
    o.imbalanceKey = imbalance;
    o.selectedKey = previewing ? "" : app.selectedKey;
    o.maxDepth = 6;
    st.tree.draw(dl, ImVec2(x + 10, r.a.y + 84), ImVec2(right - 10, r.b.y - 118), root, o);

    // Step bar.
    const ImVec2 ba(x, r.b.y - 104), bb(right, r.b.y - 22);
    glass::panel(dl, ba, bb, glass::Style::DarkInset, theme::R_INSET, 1.0f, false);
    const int total = static_cast<int>(st.steps.size());
    if (previewing) {
        const double secondsPerStep = 1.1 / (st.speed == 0 ? 0.5 : (st.speed == 2 ? 2.0 : 1.0));
        if (st.playing && motion::now() - st.stepStarted > secondsPerStep) {
            if (st.step + 1 < total) { ++st.step; st.stepStarted = motion::now(); }
            else st.playing = false;
        }
        ui::text(dl, f.small, 13.0f, ImVec2(ba.x + 18, ba.y + 14), theme::ON_DARK_MUTED,
                 "step " + std::to_string(st.step + 1) + " of " + std::to_string(total));
        const std::string caption = st.steps[static_cast<std::size_t>(st.step)].caption;
        ui::text(dl, f.semibold, 16.0f, ImVec2(ba.x + 18, ba.y + 36), theme::ON_DARK, ui::ellipsize(f.semibold, 16.0f, caption, (bb.x - ba.x) * 0.42f));
    } else {
        ui::text(dl, f.small, 13.0f, ImVec2(ba.x + 18, ba.y + 18), theme::ON_DARK_MUTED, "step player");
        ui::text(dl, f.semibold, 16.0f, ImVec2(ba.x + 18, ba.y + 40), theme::ON_DARK, "Try an insert to watch path copying step by step");
    }
    const float px0 = ba.x + (bb.x - ba.x) * 0.46f, px1 = bb.x - 260.0f;
    const float frac = total <= 1 ? (previewing ? 1.0f : 0.0f) : static_cast<float>(st.step) / static_cast<float>(total - 1);
    ui::progress(dl, ImVec2(px0, (ba.y + bb.y) * 0.5f - 3), ImVec2(px1, (ba.y + bb.y) * 0.5f + 3), motion::tween(ImGui::GetID("stepbar"), frac, 0.4f), true);
    const float cy = (ba.y + bb.y) * 0.5f;
    if (ui::roundButton("prev", ImVec2(bb.x - 212, cy), 46, fonts::icon::SKIP_BACK, ui::Tone::OnDark, !previewing || st.step == 0)) {
        --st.step;
        st.playing = false;
    }
    if (ui::roundButton("play", ImVec2(bb.x - 140, cy), 62, st.playing ? fonts::icon::PAUSE : fonts::icon::PLAY, ui::Tone::Light, !previewing)) {
        if (st.step + 1 >= total) st.step = 0;
        st.playing = !st.playing;
        st.stepStarted = motion::now();
    }
    if (ui::roundButton("next", ImVec2(bb.x - 68, cy), 46, fonts::icon::SKIP_FORWARD, ui::Tone::OnDark, !previewing || st.step + 1 >= total)) {
        ++st.step;
        st.playing = false;
    }
    const char* speeds[] = {"0.5\xC3\x97", "1\xC3\x97", "2\xC3\x97"};
    ui::segmented("speed", ImVec2(right - 330, r.a.y + 26), ImVec2(right - 140, r.a.y + 58), speeds, 3, st.speed, true);
}

// ---------------------------------------------------------------- try an insert
void tryCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    HoodState& st = app.hood;
    refreshPresets(app);
    if (!st.startPreview.empty()) {                       // screenshot option (main_gui --hood-preview)
        const std::string key = st.startPreview.find(':') == std::string::npos ? st.startPreview + ":DS" : st.startPreview;
        preview(app, key == "PRESET:DS" ? presets.keys[0] : key, "70");
        if (st.startStep >= 0 && st.startStep < static_cast<int>(st.steps.size())) { st.step = st.startStep; st.playing = false; }
        st.startPreview.clear();
    }
    app.mark("try", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 20.0f, right = r.b.x - 20.0f;
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 24), theme::TEXT, "Try an insert");
    float y = r.a.y + 58.0f;
    for (int i = 0; i < 3; ++i) {
        ImGui::PushID(i);
        glass::panel(dl, ImVec2(x, y), ImVec2(right, y + 50), glass::Style::Solid, 25.0f, 1.0f, false);
        ui::text(dl, f.semibold, 16.0f, ImVec2(x + 16, y + 15), theme::TEXT, presets.keys[i].substr(0, presets.keys[i].find(':')));
        ui::text(dl, f.ui, 13.0f, ImVec2(right - 56, y + 17), theme::MUTED, presets.labels[i], 1.0f);
        if (ui::roundButton("go", ImVec2(right - 26, y + 25), 34, fonts::icon::PLAY, ui::Tone::Ink)) preview(app, presets.keys[i], "70");
        ImGui::PopID();
        y += 60.0f;
    }
    if (st.steps.empty()) {
        if (ui::pill("random", ImVec2(x, y + 4), std::string(fonts::icon::DICES) + "  Random key", ui::Tone::Ink, true, right - x)) {
            static unsigned s = 88172645u;
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            char key[32];
            std::snprintf(key, sizeof key, "25k-%04u:DS", s % 10000);
            preview(app, key, std::to_string(40 + s % 60));
        }
    } else {
        const float half = (right - x - 10.0f) * 0.5f;
        if (ui::pill("apply", ImVec2(x, y + 4), "Apply for real", ui::Tone::Ink, true, half)) {
            app.report(app.db->set(st.pendingKey, st.pendingValue));
            app.selectedKey = st.pendingKey;
            st.steps.clear();
            st.tree.reset();
        }
        if (ui::pill("discard", ImVec2(x + half + 10, y + 4), "Discard", ui::Tone::Ghost, true, half)) {
            st.steps.clear();
            st.playing = false;
        }
    }
}

// ---------------------------------------------------------------- memory
void memoryCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    HoodState& st = app.hood;
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 20.0f, right = r.b.x - 20.0f;
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 30), theme::TEXT, "Memory");
    const char* segs[] = {"live", "1k", "10k", "100k"};
    ui::segmented("memseg", ImVec2(x + 80, r.a.y + 20), ImVec2(right, r.a.y + 60), segs, 4, st.memorySegment, false);
    // Measured with chronodb_bench, Release, Apple M5 (report §8): path-copying nodes vs copy-everything nodes.
    const double path[] = {0, 9356, 127919, 1610239};
    const double copy[] = {0, 368674, 36962978, 3685137268.0};
    double p = path[st.memorySegment], c = copy[st.memorySegment];
    if (st.memorySegment == 0) {
        const StatsReport s = app.db->stats();
        p = static_cast<double>(s.nodesAllocated);
        c = static_cast<double>(s.copyEverythingNodes);
    }
    const double ratio = p <= 0 ? 0.0 : c / p;
    char big[32], line1[64], line2[64];
    if (ratio <= 0.0) std::snprintf(big, sizeof big, "\xE2\x80\x93");
    else std::snprintf(big, sizeof big, ratio >= 100 ? "%.0f\xC3\x97" : "%.1f\xC3\x97", ratio);
    std::snprintf(line1, sizeof line1, "%.0f nodes", p);
    std::snprintf(line2, sizeof line2, "%.0f nodes", c);
    ui::text(dl, f.numL, 44.0f, ImVec2(x, r.a.y + 76), theme::INK, big);
    ui::text(dl, f.ui, 13.0f, ImVec2(x + ui::textWidth(f.numL, 44.0f, big) + 10, r.a.y + 98), theme::MUTED, "less than a full copy");
    const float by = r.a.y + 140.0f;
    const float pf = c <= 0 ? 0.0f : static_cast<float>(p / c);
    ui::text(dl, f.ui, 13.0f, ImVec2(x, by), theme::TEXT, "path copying");
    ui::text(dl, f.ui, 13.0f, ImVec2(right, by), theme::MUTED, line1, 1.0f);
    ui::progress(dl, ImVec2(x, by + 20), ImVec2(right, by + 28), motion::tween(ImGui::GetID("pbar"), pf < 0.01f && p > 0 ? 0.01f : pf, 1.0f), false);
    ui::text(dl, f.ui, 13.0f, ImVec2(x, by + 40), theme::TEXT, "copy everything");
    ui::text(dl, f.ui, 13.0f, ImVec2(right, by + 40), theme::MUTED, line2, 1.0f);
    ui::progress(dl, ImVec2(x, by + 60), ImVec2(right, by + 68), motion::tween(ImGui::GetID("cbar"), c > 0 ? 1.0f : 0.0f, 1.0f), false);
}

}  // namespace

float drawHood(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    HoodState& st = app.hood;
    const float head = sectionHeader(app, origin, width, "03 \xC2\xB7 UNDER THE HOOD", "SEE THE DATA STRUCTURES");
    const int v = app.view(), prev = v > 0 ? v - 1 : 0;
    const std::string l0 = "v" + std::to_string(prev), l1 = "v" + std::to_string(v) + " vs v" + std::to_string(prev);
    const char* modes[] = {l0.c_str(), l1.c_str(), "head"};
    const float segW = 300.0f;
    if (ui::segmented("mode", ImVec2(origin.x + width - segW, origin.y + 34), ImVec2(origin.x + width, origin.y + 78), modes, 3, st.compareMode, false)) {
        st.steps.clear();
    }

    const float G = theme::GAP;
    const float y0 = origin.y + head;
    const float H = 530.0f;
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
        place("tree", Rect{ImVec2(origin.x, y), ImVec2(origin.x + width, y + H)}, treeCard); y += H + G;
        const float half = (width - G) * 0.5f;
        place("try", Rect{ImVec2(origin.x, y), ImVec2(origin.x + half, y + 300)}, tryCard);
        place("memory", Rect{ImVec2(origin.x + half + G, y), ImVec2(origin.x + width, y + 300)}, memoryCard);
        return y + 300 - origin.y;
    }
    const float R = 322.0f;
    place("tree", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + width - R - G, y0 + H)}, treeCard);
    place("try", Rect{ImVec2(origin.x + width - R, y0), ImVec2(origin.x + width, y0 + 298)}, tryCard);
    place("memory", Rect{ImVec2(origin.x + width - R, y0 + 298 + G), ImVec2(origin.x + width, y0 + H)}, memoryCard);
    return head + H;
}

}  // namespace gui
