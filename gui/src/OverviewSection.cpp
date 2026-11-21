#include "chronodb_gui/Sections.h"

#include <cmath>
#include <cstdio>

#include "imgui_internal.h"

#include "chronodb/PointerSet.h"

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-02: the shared section header and footer.
// GUI-03: the Overview (DESIGN_SPEC §7.2) - hero wordmark + tree (Hamza), left key card + toolbar + bottom row
// (Farhan), version list (Shivam). Everything is read from the ChronoDB facade every frame; nothing is cached.

namespace gui {

float sectionHeader(App& app, ImVec2 origin, float width, const char* eyebrow, const char* title) {
    (void)app;
    (void)width;
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ui::spacedText(dl, f.label, 15.0f, origin, theme::MUTED, eyebrow, 2.0f);
    ui::text(dl, f.section, 56.0f, ImVec2(origin.x - 2.0f, origin.y + 14.0f), theme::INK, title);
    return 104.0f;
}

float drawFooter(App& app, ImVec2 origin, float width) {
    (void)app;
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const char* team[] = {"Hamza Safdar \xC2\xB7 25k-0801", "Shivam Kumar \xC2\xB7 25k-0580", "M. Farhan Abid \xC2\xB7 25k-0799"};
    float x = origin.x;
    for (const char* name : team) {
        const float w = ui::textWidth(f.ui, 14.0f, name) + 30.0f;
        dl->AddRectFilled(ImVec2(x, origin.y), ImVec2(x + w, origin.y + 34), theme::rgba(255, 255, 255, 0.55f), 17.0f);
        ui::text(dl, f.ui, 14.0f, ImVec2(x + 15, origin.y + 9), theme::TEXT, name);
        x += w + 10.0f;
    }
    ui::text(dl, f.ui, 14.0f, ImVec2(origin.x + width, origin.y + 9), theme::MUTED,
             "Data Structures \xC2\xB7 FAST-NUCES Karachi \xC2\xB7 Section B", 1.0f);
    return 60.0f;
}

namespace {

struct Rect {
    ImVec2 a, b;
    float w() const { return b.x - a.x; }
    float h() const { return b.y - a.y; }
};

std::string hhmm(long long t) {
    if (t == 0) return "--:--";
    const std::string s = Clock::format(t);
    return s.size() >= 16 ? s.substr(11, 5) : s;
}

std::string upper(std::string s) {
    for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

// "25k-0799:DS" -> "25K-0799 : DS" for the big Oswald key name.
std::string prettyKey(const std::string& key) {
    const std::size_t colon = key.find(':');
    if (colon == std::string::npos) return upper(key);
    return upper(key.substr(0, colon)) + " : " + upper(key.substr(colon + 1));
}

std::string initials(const std::string& name) {
    std::string r;
    for (std::size_t i = 0; i < name.size() && r.size() < 2; ++i) {
        if ((i == 0 || name[i - 1] == '_') && name[i] != '_') r += static_cast<char>(name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i]);
    }
    return r.empty() ? "?" : r;
}

// Depth of key in the tree (root = 1), 0 if absent. O(log n).
int depthOf(const AVLNode* n, const std::string& key) {
    int d = 1;
    while (n != nullptr) {
        if (key < n->key) n = n->left;
        else if (n->key < key) n = n->right;
        else return d;
        ++d;
    }
    return 0;
}

// Bucket that holds key in the head hash table, -1 if absent. O(buckets + n).
int bucketOf(const HashTable& table, const std::string& key) {
    for (std::size_t b = 0; b < table.bucketCount(); ++b) {
        DynamicArray<std::string> keys;
        table.bucketKeys(b, keys);
        for (std::size_t i = 0; i < keys.size(); ++i) if (keys[i] == key) return static_cast<int>(b);
    }
    return -1;
}

// Number of keys added / removed / changed between two versions (one Diff).
std::size_t changesBetween(const App& app, int from, int to) {
    DynamicArray<Change> out;
    DiffStats st{0, 0, 0, 0, 0};
    ::diff(app.rootOf(from), app.rootOf(to), out, st);
    return out.size();
}

// New vs shared nodes of version v against v-1 (what TREE --compare shows). O(n).
void newShared(const App& app, int v, std::size_t& fresh, std::size_t& shared) {
    fresh = shared = 0;
    const AVLNode* root = app.rootOf(v);
    PointerSet before;
    struct Walk {
        static void add(PointerSet& s, const AVLNode* n) { if (n && s.insert(n)) { add(s, n->left); add(s, n->right); } }
        static void count(const PointerSet& s, const AVLNode* n, std::size_t& f, std::size_t& sh) {
            if (n == nullptr) return;
            if (s.contains(n)) { sh += n->size; return; }
            ++f;
            count(s, n->left, f, sh);
            count(s, n->right, f, sh);
        }
    };
    if (v > 0) Walk::add(before, app.rootOf(v - 1));
    Walk::count(before, root, fresh, shared);
}

bool isTagged(const App& app, int v, std::string& name) {
    const HashTable& tags = app.db->tags();
    for (std::size_t b = 0; b < tags.bucketCount(); ++b) {
        DynamicArray<std::string> names;
        tags.bucketKeys(b, names);
        for (std::size_t i = 0; i < names.size(); ++i) {
            std::string value;
            if (tags.get(names[i], value) && value == std::to_string(v)) { name = names[i]; return true; }
        }
    }
    return false;
}

void card(ImDrawList* dl, const Rect& r, bool dark, float rounding = theme::R_CARD) {
    glass::panel(dl, r.a, r.b, dark ? glass::Style::Dark : glass::Style::Light, rounding);
}

// ---------------------------------------------------------------- left: selected key (Farhan)
void keyCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    app.mark("key_card", r.a, r.b);
    card(dl, r, true);
    const float x = r.a.x + 22.0f, right = r.b.x - 22.0f;
    float y = r.a.y + 22.0f;
    OverviewState& st = app.overview;
    const std::string& key = app.selectedKey;
    DynamicArray<ChangeEvent> events;
    if (!key.empty()) app.db->history(key, events);
    const std::string lastV = events.empty() ? "v\xE2\x80\x93" : "v" + std::to_string(events.back().version);
    const char* segs[] = {"Key", "Selected", lastV.c_str()};
    ui::segmented("keyseg", ImVec2(x, y), ImVec2(right, y + 40), segs, 3, st.keySegment, true);
    y += 62.0f;
    if (key.empty()) {
        ui::text(dl, f.titleL, 30.0f, ImVec2(x, y), theme::ON_DARK, "NO KEY YET");
        ui::text(dl, f.regular, 14.0f, ImVec2(x, y + 50), theme::ON_DARK_MUTED, "Add a key or load the sample class");
        ui::text(dl, f.regular, 14.0f, ImVec2(x, y + 70), theme::ON_DARK_MUTED, "with the toolbar to start.");
        return;
    }
    ui::text(dl, f.titleL, 32.0f, ImVec2(x, y), theme::ON_DARK, ui::ellipsize(f.titleL, 32.0f, prettyKey(key), right - x));
    y += 58.0f;

    // Value (depends on the segment) and "changed in".
    std::string value;
    if (st.keySegment == 0) {
        value = app.db->get(key, value) ? value : "(nil)";
    } else if (st.keySegment == 1) {
        bool found = false;
        app.db->getAt(key, "v" + std::to_string(app.view()), value, found);
        if (!found) value = "(nil)";
    } else if (!events.empty()) {
        const ChangeEvent& last = events.back();
        const std::string now = last.deleted ? "deleted" : last.value;
        value = events.size() >= 2 ? (events[events.size() - 2].deleted ? "deleted" : events[events.size() - 2].value) + " \xE2\x86\x92 " + now : now;
    }
    std::string changed;
    for (std::size_t i = events.size() > 3 ? events.size() - 3 : 0; i < events.size(); ++i) {
        if (!changed.empty()) changed += " \xC2\xB7 ";
        changed += "v" + std::to_string(events[i].version);
    }
    const float mid = x + (right - x) * 0.52f;
    ui::text(dl, f.ui, 14.0f, ImVec2(x, y), theme::ON_DARK_MUTED, "Value");
    ui::text(dl, f.semibold, 17.0f, ImVec2(x, y + 20), theme::ON_DARK, ui::ellipsize(f.semibold, 17.0f, value, mid - x - 12));
    dl->AddLine(ImVec2(mid - 6, y + 2), ImVec2(mid - 6, y + 40), theme::rgba(255, 255, 255, 0.14f));
    ui::text(dl, f.ui, 14.0f, ImVec2(mid + 8, y), theme::ON_DARK_MUTED, "Changed in");
    ui::text(dl, f.ui, 16.0f, ImVec2(mid + 8, y + 21), theme::ON_DARK, ui::ellipsize(f.ui, 16.0f, changed, right - mid - 8));
    y += 58.0f;

    // Tree depth bar.
    const AVLNode* head = app.rootOf(app.db->versions().head());
    const int depth = depthOf(head, key), height = pavl::height(head);
    ui::text(dl, f.ui, 14.0f, ImVec2(x, y), theme::ON_DARK_MUTED, "Tree depth");
    ui::progress(dl, ImVec2(x + 112, y + 6), ImVec2(right - 46, y + 11),
                 motion::tween(ImGui::GetID("depth"), height == 0 ? 0.0f : static_cast<float>(depth) / height, 1.0f), true);
    ui::text(dl, f.ui, 14.0f, ImVec2(right, y), theme::ON_DARK_MUTED, std::to_string(depth) + " / " + std::to_string(height), 1.0f);
    y += 36.0f;

    // Last changed by.
    ChangeEvent ev{0, "", false, ""};
    VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
    const bool hasBlame = app.db->blame(key, ev, info).ok;
    ui::avatar(dl, ImVec2(x + 19, y + 19), 38, hasBlame ? initials(info.author) : "?", true);
    ui::spacedText(dl, f.small, 11.0f, ImVec2(x + 48, y + 3), theme::ON_DARK_MUTED, "LAST CHANGED BY", 1.0f);
    ui::text(dl, f.ui, 14.0f, ImVec2(x + 48, y + 18), theme::ON_DARK,
             hasBlame ? upper(info.author) + " \xC2\xB7 " + hhmm(info.time) : "\xE2\x80\x94");
    if (ui::roundButton("key_hist", ImVec2(right - 17, y + 19), 34, fonts::icon::HISTORY, ui::Tone::OnDark)) app.scrollTo(TIME_TRAVEL);
    y += 56.0f;

    // Tiles: hash bucket and number of versions that changed this key.
    const int bucket = bucketOf(app.db->table(), key);
    const float tileW = (right - x - 12.0f) * 0.5f;
    const float tileH = r.b.y - 72.0f - y > 120.0f ? 120.0f : r.b.y - 72.0f - y;
    if (tileH > 70.0f) {
        const std::size_t longest = app.db->table().longestChain();
        const float bucketFill = longest == 0 || bucket < 0 ? 0.3f : 0.3f + 0.4f * app.db->table().chainLength(static_cast<std::size_t>(bucket)) / longest;
        ui::tile(dl, ImVec2(x, y), ImVec2(x + tileW, y + tileH), "Bucket", bucket < 0 ? "\xE2\x80\x94" : "#" + std::to_string(bucket), bucketFill);
        ui::tile(dl, ImVec2(x + tileW + 12, y), ImVec2(right, y + tileH), "Versions", std::to_string(events.size()),
                 0.3f + 0.05f * static_cast<float>(events.size() > 8 ? 8 : events.size()));
    }

    // History / Blame.
    const float by = r.b.y - 56.0f;
    const float bw = (right - x - 10.0f) * 0.5f;
    if (ui::pill("key_history", ImVec2(x, by), std::string(fonts::icon::HISTORY) + "  History", ui::Tone::OnDark, false, bw)) {
        app.scrollTo(TIME_TRAVEL);
    }
    if (ui::pill("key_blame", ImVec2(x + bw + 10, by), std::string(fonts::icon::USER) + "  Blame", ui::Tone::OnDark, false, bw)) {
        if (hasBlame) app.toast("v" + std::to_string(ev.version) + " by " + info.author + " at " + hhmm(info.time) + ": \"" + info.message + "\"");
        else app.toast("no history for " + key, false);
    }
}

// ---------------------------------------------------------------- toolbar (Farhan)
void toolbar(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    OverviewState& st = app.overview;
    app.mark("toolbar", r.a, r.b);
    float x = r.a.x;
    const float cy = r.a.y + 23.0f;
    const std::string add = std::string(fonts::icon::PLUS) + "  Add key";
    app.mark("add_key", ImVec2(x, r.a.y + 1), ImVec2(x + ui::pillWidth(add), r.a.y + 45));
    if (ui::pill("tb_add", ImVec2(x, r.a.y + 1), add, ui::Tone::Ink)) ui::openPopover("add_pop");
    const ImVec2 addAnchor(x, r.a.y + 52);
    x += ui::pillWidth(add) + 10.0f;
    app.mark("sample", ImVec2(x, cy - 23), ImVec2(x + 46, cy + 23));
    if (ui::roundButton("tb_sample", ImVec2(x + 23, cy), 46, fonts::icon::LAYERS, ui::Tone::Ink)) app.loadSampleClass();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Load sample class");
    x += 56.0f;
    if (ui::roundButton("tb_random", ImVec2(x + 23, cy), 46, fonts::icon::DICES, ui::Tone::Ink)) app.addRandom(1000);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Add 1,000 random marks");
    x += 56.0f;
    const ImVec2 editAnchor(x, r.a.y + 52);
    if (ui::roundButton("tb_edit", ImVec2(x + 23, cy), 46, fonts::icon::PENCIL, ui::Tone::Ink, app.selectedKey.empty())) {
        std::string value;
        if (!app.db->get(app.selectedKey, value)) value = "";
        std::snprintf(st.editBuffer, sizeof st.editBuffer, "%s", value.c_str());
        ui::openPopover("edit_pop");
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Edit selected key");
    x += 56.0f;
    if (ui::roundButton("tb_group", ImVec2(x + 23, cy), 46, fonts::icon::LINK, app.txnOpen ? ui::Tone::Light : ui::Tone::Ink)) {
        if (!app.txnOpen) {
            const Status s = app.db->begin();
            app.txnOpen = s.ok;
            app.report(s, "Group changes: edits are staged until Commit");
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Group changes (one transaction)");
    x += 60.0f;
    if (app.txnOpen) {
        const std::string staged = std::to_string(app.db->stagedCount()) + " staged";
        dl->AddRectFilled(ImVec2(x, r.a.y + 6), ImVec2(x + ui::textWidth(f.ui, 13.0f, staged) + 24, r.a.y + 40), theme::rgba(255, 255, 255, 0.7f), 17.0f);
        ui::text(dl, f.ui, 13.0f, ImVec2(x + 12, r.a.y + 15), theme::TEXT, staged);
        x += ui::textWidth(f.ui, 13.0f, staged) + 32.0f;
        if (ui::pill("tb_commit", ImVec2(x, r.a.y + 6), "Commit", ui::Tone::Ink, false)) {
            app.report(app.db->commit(""));
            app.txnOpen = false;
        }
        x += ui::pillWidth("Commit", false) + 8.0f;
        if (ui::pill("tb_cancel", ImVec2(x, r.a.y + 6), "Cancel", ui::Tone::Ghost, false)) {
            app.report(app.db->abort());
            app.txnOpen = false;
        }
    }
    if (ui::roundButton("tb_full", ImVec2(r.b.x - 23, cy), 46, fonts::icon::EXPAND, st.fullScreen ? ui::Tone::Ink : ui::Tone::Light)) {
        st.fullScreen = !st.fullScreen;
    }

    // Add key popover: roll number + subject chips + mark stepper.
    if (ui::beginPopover("add_pop", addAnchor, ImVec2(330, 268))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ui::text(pd, f.semibold, 17.0f, p, theme::TEXT, "Add a mark");
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 32));
        ImGui::SetNextItemWidth(294);
        ImGui::InputTextWithHint("##roll", "roll number, e.g. 25k-0123", st.rollBuffer, sizeof st.rollBuffer);
        const char* subjects[] = {"DS", "OOP", "COAL", "DISC"};
        float cx = p.x;
        for (int i = 0; i < 4; ++i) {
            ImGui::PushID(i);
            if (ui::chip("subj", ImVec2(cx, p.y + 82), subjects[i], st.subject == i)) st.subject = i;
            ImGui::PopID();
            cx += ui::textWidth(f.ui, 14.0f, subjects[i]) + 38.0f;
        }
        ui::text(pd, f.ui, 14.0f, ImVec2(p.x, p.y + 138), theme::MUTED, "Mark");
        ui::stepper("mark", ImVec2(p.x + 60, p.y + 128), st.mark, 0, 100);
        if (ui::pill("add_go", ImVec2(p.x, p.y + 182), std::string(fonts::icon::PLUS) + "  Add", ui::Tone::Ink, true, 294)) {
            const std::string key = std::string(st.rollBuffer) + ":" + subjects[st.subject];
            if (st.rollBuffer[0] == '\0') {
                app.toast("type a roll number first", false);
            } else {
                app.report(app.db->set(key, std::to_string(st.mark)));
                app.selectedKey = key;
                ImGui::CloseCurrentPopup();
            }
        }
        ui::endPopover();
    }
    // Edit popover: new value, Save, Delete.
    if (ui::beginPopover("edit_pop", editAnchor, ImVec2(300, 190))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ui::text(pd, f.semibold, 17.0f, p, theme::TEXT, ui::ellipsize(f.semibold, 17.0f, "Edit " + app.selectedKey, 264));
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 32));
        ImGui::SetNextItemWidth(264);
        ImGui::InputText("##edit", st.editBuffer, sizeof st.editBuffer);
        if (ui::pill("edit_save", ImVec2(p.x, p.y + 96), "Save", ui::Tone::Ink, true, 127)) {
            app.report(app.db->set(app.selectedKey, st.editBuffer));
            ImGui::CloseCurrentPopup();
        }
        if (ui::pill("edit_del", ImVec2(p.x + 137, p.y + 96), std::string(fonts::icon::TRASH) + "  Delete", ui::Tone::Ghost, true, 127)) {
            app.report(app.db->del(app.selectedKey));
            ImGui::CloseCurrentPopup();
        }
        ui::endPopover();
    }
}

// ---------------------------------------------------------------- hero stage (Hamza)
void heroStage(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    app.mark("hero", r.a, r.b);
    card(dl, r, false);
    dl->AddRectFilled(r.a, r.b, theme::rgba(255, 255, 255, 0.18f), theme::R_CARD);
    const float cx = (r.a.x + r.b.x) * 0.5f;
    ui::spacedText(dl, f.label, 15.0f, ImVec2(cx, r.a.y + 46.0f), theme::MUTED, "A DATABASE THAT NEVER FORGETS", 4.2f, 0.5f);

    // Wordmark with a vertical ink-to-grey gradient (vertex shading over the glyph quads).
    float heroSize = 124.0f;
    if (ui::textWidth(f.hero, heroSize, "CHRONODB") > r.w() - 60.0f) heroSize = 124.0f * (r.w() - 60.0f) / ui::textWidth(f.hero, 124.0f, "CHRONODB");
    const float wordY = r.a.y + 70.0f;
    const int start = dl->VtxBuffer.Size;
    ui::spacedText(dl, f.hero, heroSize, ImVec2(cx, wordY), theme::WHITE, "CHRONODB", heroSize * 0.012f, 0.5f);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, start, dl->VtxBuffer.Size, ImVec2(cx, wordY + heroSize * 0.18f),
                                                  ImVec2(cx, wordY + heroSize * 1.02f), theme::WORD_TOP, theme::WORD_BOTTOM);

    // Floating head tree (8 px on a 6 s sine). Nodes new in the shown version = black, others outlined.
    const int v = app.view();
    const float bob = static_cast<float>(std::sin(motion::now() * 2.0 * 3.14159265 / 6.0)) * 8.0f;
    TreeView::Options o;
    o.dark = false;
    o.nodeDiameter = 42.0f;
    o.maxNodeDiameter = 42.0f;
    o.labelSize = 11.0f;
    o.compareWith = v > 0 ? app.rootOf(v - 1) : nullptr;
    o.allNew = true;
    o.selectedKey = app.selectedKey;
    o.maxDepth = 5;
    app.overview.heroTree.draw(dl, ImVec2(r.a.x + 70.0f, wordY + heroSize * 0.78f + bob), ImVec2(r.b.x - 70.0f, r.b.y - 74.0f + bob),
                               app.rootOf(v), o);

    // Version scrubber: drag to select the version for the whole page.
    const int head = app.db->versions().head();
    const float tx0 = r.a.x + 70.0f, tx1 = r.b.x - 82.0f, ty = r.b.y - 34.0f;
    ui::text(dl, f.ui, 14.0f, ImVec2(r.a.x + 36.0f, ty - 9.0f), theme::MUTED, "v0");
    ui::text(dl, f.ui, 14.0f, ImVec2(r.b.x - 36.0f, ty - 9.0f), theme::MUTED, "head", 1.0f);
    app.mark("scrubber", ImVec2(r.a.x + 20, ty - 30), ImVec2(r.b.x - 20, ty + 22));
    bool hovered = false;
    ui::hit("scrub", ImVec2(tx0 - 10, ty - 16), ImVec2(tx1 + 10, ty + 16), &hovered);
    if (ImGui::IsItemActive() && head > 0) {
        float t = (ImGui::GetIO().MousePos.x - tx0) / (tx1 - tx0);
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        const int picked = static_cast<int>(t * head + 0.5f);
        app.selectedVersion = picked == head ? -1 : picked;
    }
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    const float frac = head == 0 ? 1.0f : static_cast<float>(v) / static_cast<float>(head);
    const float knobX = tx0 + (tx1 - tx0) * motion::tween(ImGui::GetID("knob"), frac, 0.5f);
    dl->AddRectFilled(ImVec2(tx0, ty - 3), ImVec2(tx1, ty + 3), theme::rgba(18, 18, 20, 0.12f), 3.0f);
    dl->AddRectFilled(ImVec2(tx0, ty - 3), ImVec2(knobX, ty + 3), theme::INK, 3.0f);
    const int step = head <= 40 ? 1 : (head + 39) / 40;
    for (int i = 0; i <= head; i += step) {
        const float tx = tx0 + (tx1 - tx0) * (head == 0 ? 1.0f : static_cast<float>(i) / head);
        dl->AddLine(ImVec2(tx, ty - 9), ImVec2(tx, ty + 9), tx <= knobX ? theme::INK : theme::rgba(18, 18, 20, 0.25f), 1.5f);
    }
    dl->AddCircleFilled(ImVec2(knobX, ty + 2), 15.0f, theme::rgba(0, 0, 0, 0.12f), 32);
    dl->AddCircleFilled(ImVec2(knobX, ty), 14.0f, theme::WHITE, 32);
    dl->AddCircleFilled(ImVec2(knobX, ty), 9.0f, theme::INK, 32);
    if (hovered || ImGui::IsItemActive()) {
        ui::text(dl, f.ui, 13.0f, ImVec2(knobX, ty - 38), theme::TEXT, "v" + std::to_string(v), 0.5f);
    }
}

// ---------------------------------------------------------------- right: version list (Shivam)
void versionList(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    OverviewState& st = app.overview;
    app.mark("version_list", r.a, r.b);
    card(dl, r, true);
    const float x = r.a.x + 16.0f, right = r.b.x - 16.0f;
    ui::text(dl, f.title, 27.0f, ImVec2(r.a.x + 24.0f, r.a.y + 24.0f), theme::ON_DARK, "VERSION LIST");
    if (ui::roundButton("vl_filter", ImVec2(right - 18, r.a.y + 42), 36, fonts::icon::SLIDERS, ui::Tone::OnDark)) {
        st.versionFilter = (st.versionFilter + 1) % 3;
        const char* names[] = {"showing all versions", "showing versions by " , "showing tagged versions"};
        app.toast(st.versionFilter == 1 ? std::string(names[1]) + app.author : names[st.versionFilter]);
    }
    const VersionTable& vt = app.db->versions();
    const int head = vt.head();
    float y = r.a.y + 76.0f;
    const float cardH = 122.0f;
    std::size_t maxNew = 1;
    for (int v = head; v > 0 && v > head - 30; --v) if (vt.info(v).newNodes > maxNew) maxNew = vt.info(v).newNodes;
    int shown = 0;
    for (int v = head; v >= 1 && y + cardH < r.b.y - 70.0f; --v) {
        const VersionInfo& vi = vt.info(v);
        std::string tagName;
        const bool tagged = isTagged(app, v, tagName);
        if (st.versionFilter == 1 && vi.author != app.author) continue;
        if (st.versionFilter == 2 && !tagged) continue;
        ImGui::PushID(v);
        const ImVec2 a(x, y), b(right, y + cardH);
        bool hovered = false;
        if (ui::hit("vcard", a, ImVec2(b.x - 110, b.y), &hovered)) app.selectedVersion = v == head ? -1 : v;
        const float slide = hovered ? -2.8f : 0.0f;   // 4 px in the spec, 30% calmer
        const ImVec2 sa(a.x + slide, a.y), sb(b.x + slide, b.y);
        glass::panel(dl, sa, sb, app.view() == v ? glass::Style::Solid : glass::Style::Strong, theme::R_VERSION, 1.0f, false);
        if (app.view() == v) dl->AddRect(sa, sb, theme::INK, theme::R_VERSION, 0, 2.0f);
        ui::text(dl, f.title, 22.0f, ImVec2(sa.x + 18, sa.y + 14), theme::INK,
                 ui::ellipsize(f.title, 22.0f, "V" + std::to_string(v) + " \xC2\xB7 " + upper(vi.author), sb.x - sa.x - 120));
        std::string tagText;
        if (tagged) tagText = "tagged";
        else if (vi.newNodes == 0) tagText = "0 new nodes";
        else {
            const std::size_t n = changesBetween(app, v - 1, v);
            tagText = std::to_string(n) + (n == 1 ? " change" : " changes");
        }
        ui::tag(dl, ImVec2(sb.x - 16 - ui::textWidth(f.small, 12.0f, tagText) - 22, sa.y + 18), tagText, ui::TagKind::Neutral);
        const std::string msg = (tagged ? "tag: " + tagName : "\xE2\x80\x9C" + vi.message + "\xE2\x80\x9D") + " \xC2\xB7 " + hhmm(vi.time);
        ui::text(dl, f.ui, 13.0f, ImVec2(sa.x + 18, sa.y + 48), theme::MUTED, ui::ellipsize(f.ui, 13.0f, msg, sb.x - sa.x - 36));
        ui::text(dl, f.small, 12.0f, ImVec2(sa.x + 18, sa.y + 74), theme::MUTED, "new");
        ui::text(dl, f.small, 12.0f, ImVec2(sa.x + 18, sa.y + 88), theme::MUTED, "nodes");
        ui::progress(dl, ImVec2(sa.x + 70, sa.y + 86), ImVec2(sb.x - 104, sa.y + 92),
                     motion::tween(ImGui::GetID("bar"), static_cast<float>(vi.newNodes) / static_cast<float>(maxNew), 1.0f), false);
        if (ui::pill("restore", ImVec2(sb.x - 92, sa.y + 72), "Restore", ui::Tone::Ink, false, 78)) {
            app.report(app.db->rollback("v" + std::to_string(v)));
            app.selectedVersion = -1;
        }
        ImGui::PopID();
        y += cardH + 12.0f;
        ++shown;
    }
    if (shown == 0) {
        ui::text(dl, f.regular, 14.0f, ImVec2(r.a.x + 24, y + 6), theme::ON_DARK_MUTED,
                 head == 0 ? "No versions yet: every change makes one." : "No version matches the filter.");
    }
    const std::string all = "All " + std::to_string(head + 1) + " versions  " + fonts::icon::CHEVRON_RIGHT;
    if (ui::pill("vl_all", ImVec2(x, r.b.y - 58), all, ui::Tone::OnDark, true, right - x)) ui::openPopover("all_versions");
    if (ui::beginPopover("all_versions", ImVec2(r.a.x - 120, r.b.y - 470), ImVec2(430, 460), true)) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        ui::text(pd, f.title, 24.0f, ImGui::GetCursorScreenPos(), theme::ON_DARK, "ALL VERSIONS");
        ImGui::Dummy(ImVec2(0, 40));
        ImGui::BeginChild("versions_scroll", ImVec2(394, 380), false);
        ImDrawList* cd = ImGui::GetWindowDrawList();
        for (int v = head; v >= 0; --v) {
            const VersionInfo& vi = vt.info(v);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::PushID(v);
            bool hov = false;
            if (ui::hit("row", p, ImVec2(p.x + 300, p.y + 40), &hov)) app.selectedVersion = v == head ? -1 : v;
            cd->AddRectFilled(p, ImVec2(p.x + 386, p.y + 40), theme::rgba(255, 255, 255, hov ? 0.12f : 0.06f), 14);
            ui::text(cd, f.bold, 15.0f, ImVec2(p.x + 12, p.y + 11), theme::ON_DARK, "v" + std::to_string(v));
            ui::text(cd, f.ui, 13.0f, ImVec2(p.x + 56, p.y + 12), theme::ON_DARK_MUTED,
                     ui::ellipsize(f.ui, 13.0f, vi.author + " \xC2\xB7 " + vi.message + " \xC2\xB7 " + hhmm(vi.time), 230));
            if (v > 0 && ui::pill("r", ImVec2(p.x + 300, p.y + 5), "Restore", ui::Tone::OnDark, false, 80)) {
                app.report(app.db->rollback("v" + std::to_string(v)));
                app.selectedVersion = -1;
            }
            ImGui::PopID();
            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 46));
        }
        ImGui::Dummy(ImVec2(0, 4));
        ImGui::EndChild();
        ui::endPopover();
    }
}

// ---------------------------------------------------------------- bottom row (Farhan)
void bottomRow(App& app, ImDrawList* dl, const Rect& tree, const Rect& memory, const Rect& undo, const Rect& hash, const Rect& integ) {
    const fonts::Set& f = fonts::get();
    const int v = app.view();
    // Tree view mini card (-> Under the Hood).
    card(dl, tree, true);
    std::size_t fresh = 0, shared = 0;
    newShared(app, v, fresh, shared);
    ui::text(dl, f.title, 27.0f, ImVec2(tree.a.x + 22, tree.a.y + 22), theme::ON_DARK, "TREE VIEW");
    ui::text(dl, f.ui, 14.0f, ImVec2(tree.a.x + 22, tree.a.y + 60), theme::ON_DARK_MUTED,
             std::to_string(fresh) + " new \xC2\xB7 " + std::to_string(shared) + " shared");
    TreeView::Options o;
    o.dark = true;
    o.nodeDiameter = 24.0f;
    o.maxNodeDiameter = 24.0f;
    o.labels = false;
    o.compareWith = v > 0 ? app.rootOf(v - 1) : nullptr;
    o.allNew = true;
    o.maxDepth = 3;
    app.overview.miniTree.draw(dl, ImVec2(tree.a.x + 40, tree.a.y + 92), ImVec2(tree.b.x - 24, tree.b.y - 18), app.rootOf(v), o);
    if (ui::hit("to_hood", tree.a, tree.b)) app.scrollTo(HOOD);

    // Memory saved.
    const StatsReport s = app.db->stats();
    card(dl, memory, false, theme::R_CARD - 4);
    const float ratio = s.nodesAllocated == 0 ? 0.0f : static_cast<float>(s.copyEverythingNodes) / static_cast<float>(s.nodesAllocated);
    char buf[32];
    if (ratio <= 0.0f) std::snprintf(buf, sizeof buf, "\xE2\x80\x93");   // nothing stored yet
    else std::snprintf(buf, sizeof buf, "%.1f\xC3\x97", static_cast<double>(motion::countUp(ImGui::GetID("ratio"), ratio)));
    ui::text(dl, f.semibold, 16.0f, ImVec2(memory.a.x + 20, memory.a.y + 30), theme::TEXT, "Memory saved");
    ui::text(dl, f.ui, 13.0f, ImVec2(memory.a.x + 20, memory.a.y + 54), theme::MUTED, "vs full copy");
    ui::progress(dl, ImVec2(memory.a.x + 20, memory.a.y + 78), ImVec2(memory.a.x + memory.w() * 0.46f, memory.a.y + 84),
                 motion::tween(ImGui::GetID("memfrac"), ratio <= 0 ? 0.0f : 1.0f - 1.0f / (ratio > 1.0f ? ratio : 1.0f), 1.0f), false);
    ui::text(dl, f.numL, 44.0f, ImVec2(memory.b.x - 18, memory.a.y + 30), theme::INK, buf, 1.0f);

    // Undo card.
    card(dl, undo, false, theme::R_CARD - 4);
    ui::text(dl, f.semibold, 16.0f, ImVec2(undo.a.x + 20, undo.a.y + 36), theme::TEXT, "Undo");
    ui::text(dl, f.ui, 13.0f, ImVec2(undo.a.x + 20, undo.a.y + 60), theme::MUTED, "O(1), 0 nodes");
    const float ucy = (undo.a.y + undo.b.y) * 0.5f;
    if (ui::roundButton("bu_undo", ImVec2(undo.b.x - 88, ucy), 36, fonts::icon::UNDO, app.db->canUndo() ? ui::Tone::Ink : ui::Tone::Light)) {
        app.report(app.txnOpen ? Status{false, "finish the transaction first"} : app.db->undo());
    }
    if (ui::roundButton("bu_redo", ImVec2(undo.b.x - 40, ucy), 36, fonts::icon::REDO, app.db->canRedo() ? ui::Tone::Ink : ui::Tone::Light)) {
        app.report(app.txnOpen ? Status{false, "finish the transaction first"} : app.db->redo());
    }

    // Hash table bars: one bar per bucket (grouped when there are many), height = chain length.
    card(dl, hash, false, theme::R_CARD - 4);
    const HashTable& t = app.db->table();
    ui::text(dl, f.semibold, 16.0f, ImVec2(hash.a.x + 20, hash.a.y + 24), theme::TEXT, "Hash table");
    ui::text(dl, f.ui, 13.0f, ImVec2(hash.b.x - 20, hash.a.y + 26), theme::MUTED, std::to_string(t.bucketCount()) + " buckets", 1.0f);
    const std::size_t buckets = t.bucketCount();
    const std::size_t groups = buckets > 32 ? 32 : buckets;
    const std::size_t per = (buckets + groups - 1) / groups;
    std::size_t tallest = 1;
    DynamicArray<std::size_t> heights;
    for (std::size_t g = 0; g < groups; ++g) {
        std::size_t h = 0;
        for (std::size_t b = g * per; b < (g + 1) * per && b < buckets; ++b) h += t.chainLength(b);
        heights.push_back(h);
        if (h > tallest) tallest = h;
    }
    const float bx0 = hash.a.x + 20, bx1 = hash.b.x - 20, by1 = hash.b.y - 50, by0 = hash.a.y + 62;
    const float slot = (bx1 - bx0) / static_cast<float>(groups);
    for (std::size_t g = 0; g < groups; ++g) {
        const float hh = heights[g] == 0 ? 4.0f : (by1 - by0) * motion::tween(ImGui::GetID(static_cast<int>(g) + 500), static_cast<float>(heights[g]) / tallest, 1.0f);
        const ImVec2 a(bx0 + slot * g + slot * 0.2f, by1 - hh), b(bx0 + slot * (g + 1) - slot * 0.2f, by1);
        dl->AddRectFilled(a, b, heights[g] == 0 ? theme::rgba(18, 18, 20, 0.12f) : theme::INK, 3.0f);
    }
    char load[32];
    std::snprintf(load, sizeof load, "load %.2f", static_cast<double>(t.loadFactor()));
    ui::text(dl, f.ui, 13.0f, ImVec2(bx0, by1 + 10), theme::TEXT, "0");
    ui::text(dl, f.ui, 13.0f, ImVec2((bx0 + bx1) * 0.5f, by1 + 10), theme::TEXT, load, 0.5f);
    ui::text(dl, f.ui, 13.0f, ImVec2(bx1, by1 + 10), theme::TEXT, std::to_string(buckets - 1), 1.0f);

    // Integrity card (-> Integrity).
    card(dl, integ, true);
    const float icx = (integ.a.x + integ.b.x) * 0.5f;
    dl->AddCircleFilled(ImVec2(icx, integ.a.y + 88), 38.0f, theme::rgba(255, 255, 255, 0.10f), 48);
    ui::text(dl, f.iconL, 34.0f, ImVec2(icx, integ.a.y + 70), theme::ON_DARK, fonts::icon::SHIELD_CHECK, 0.5f);
    ui::text(dl, f.titleL, 32.0f, ImVec2(icx, integ.a.y + 136), theme::ON_DARK, "INTEGRITY", 0.5f);
    const int sealed = app.db->versions().head() + 1;   // v0..head, same count as the Integrity section
    ui::text(dl, f.ui, 14.0f, ImVec2(icx, integ.a.y + 188), theme::ON_DARK_MUTED,
             std::to_string(sealed) + (sealed == 1 ? " version sealed" : " versions sealed"), 0.5f);
    if (ui::hit("to_integrity", integ.a, integ.b)) app.scrollTo(INTEGRITY);
}

}  // namespace

float drawOverview(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float G = theme::GAP;
    const float x0 = origin.x, y0 = origin.y;
    const bool full = app.overview.fullScreen;
    int order = 0;
    auto reveal = [&](const char* id, const Rect& r) {
        motion::beginReveal(dl, ImGui::GetID(id), r.a, r.b, app.viewTop, app.viewBottom, order++);
    };

    if (app.narrow) {
        // §8: below 1180 px the hero grid stacks: left card, hero, version list, bottom row.
        float y = y0;
        const Rect key{ImVec2(x0, y), ImVec2(x0 + width, y + 540)}; y += 540 + G;
        const Rect tools{ImVec2(x0, y), ImVec2(x0 + width, y + 46)}; y += 46 + G;
        const Rect hero{ImVec2(x0, y), ImVec2(x0 + width, y + 520)}; y += 520 + G;
        const Rect list{ImVec2(x0, y), ImVec2(x0 + width, y + 620)}; y += 620 + G;
        const float half = (width - G) * 0.5f;
        const Rect tree{ImVec2(x0, y), ImVec2(x0 + half, y + 250)};
        const Rect integ{ImVec2(x0 + half + G, y), ImVec2(x0 + width, y + 250)}; y += 250 + G;
        const Rect memory{ImVec2(x0, y), ImVec2(x0 + half, y + 117)};
        const Rect undo{ImVec2(x0, y + 133), ImVec2(x0 + half, y + 250)};
        const Rect hash{ImVec2(x0 + half + G, y), ImVec2(x0 + width, y + 250)}; y += 250;
        reveal("key", key); keyCard(app, dl, key); motion::endReveal(dl);
        toolbar(app, dl, tools);
        reveal("hero", hero); heroStage(app, dl, hero); motion::endReveal(dl);
        reveal("list", list); versionList(app, dl, list); motion::endReveal(dl);
        reveal("bottom", Rect{tree.a, hash.b}); bottomRow(app, dl, tree, memory, undo, hash, integ); motion::endReveal(dl);
        return y - y0;
    }

    const float L = 300.0f, R = 312.0f;
    const float midX = full ? x0 : x0 + L + G;
    const float midW = full ? width : width - L - R - 2.0f * G;
    const Rect tools{ImVec2(midX, y0), ImVec2(midX + midW, y0 + 46)};
    const Rect hero{ImVec2(midX, y0 + 46 + G), ImVec2(midX + midW, y0 + 46 + G + 520)};
    const float topH = 46 + G + 520;
    const float bottomY = y0 + topH + G;
    if (!full) {
        const Rect key{ImVec2(x0, y0), ImVec2(x0 + L, y0 + topH)};
        reveal("key", key); keyCard(app, dl, key); motion::endReveal(dl);
    }
    toolbar(app, dl, tools);
    reveal("hero", hero); heroStage(app, dl, hero); motion::endReveal(dl);
    if (!full) {
        const Rect list{ImVec2(x0 + width - R, y0), ImVec2(x0 + width, bottomY + 250)};
        reveal("list", list); versionList(app, dl, list); motion::endReveal(dl);
    }
    const float bw = full ? (width - 3 * G - L) : midW;
    const float bx = full ? x0 + L + G : midX;
    const float smallW = (bw - 2 * G) * 0.305f;
    const Rect tree{ImVec2(full ? x0 : x0, bottomY), ImVec2((full ? x0 : x0) + L, bottomY + 250)};
    const Rect memory{ImVec2(bx, bottomY), ImVec2(bx + smallW, bottomY + 117)};
    const Rect undo{ImVec2(bx, bottomY + 133), ImVec2(bx + smallW, bottomY + 250)};
    const Rect hash{ImVec2(bx + smallW + G, bottomY), ImVec2(bx + 2 * smallW + G, bottomY + 250)};
    const Rect integ{ImVec2(bx + 2 * smallW + 2 * G, bottomY), ImVec2(bx + bw, bottomY + 250)};
    reveal("bottom", Rect{tree.a, integ.b}); bottomRow(app, dl, tree, memory, undo, hash, integ); motion::endReveal(dl);
    return topH + G + 250.0f;
}

}  // namespace gui
