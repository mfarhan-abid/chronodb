#include "chronodb_gui/Sections.h"

#include <cstdio>
#include <fstream>

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-07: Guided Demo (DESIGN_SPEC §7.6), driver Farhan, scene text by all.
// demo/story.txt is parsed into scenes (#SCENE title, #SAY narration, other lines = commands). Each scene ACTUALLY runs
// its commands on the separate demo ChronoDB (App::demoDb) through the console's CommandParser, so the GUI shows real
// results. Jumping backwards rebuilds the demo database and replays the scenes up to the chosen one.
// Presenters: Hamza scenes 1-2, Shivam 3-5, Farhan 6-8.

namespace gui {

namespace {

struct Rect {
    ImVec2 a, b;
};

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

std::string capitalise(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32);
    return s;
}

std::string upper(std::string s) {
    for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
    return s;
}

// "1 · The class" -> "The class"; "Under the hood: path copying" -> the shorter side; drop ", as a transaction".
std::string shortTitle(const std::string& raw) {
    std::string t = raw;
    const std::size_t dot = t.find("\xC2\xB7");
    if (dot != std::string::npos) t = trim(t.substr(dot + 2));
    const std::size_t comma = t.find(',');
    if (comma != std::string::npos) t = t.substr(0, comma);
    const std::size_t colon = t.find(':');
    if (colon != std::string::npos) {
        const std::string left = trim(t.substr(0, colon)), right = trim(t.substr(colon + 1));
        t = left.size() <= right.size() ? left : right;
    }
    return capitalise(trim(t));
}

void load(DemoState& st) {
    st.loaded = true;
    std::ifstream in(App::projectFile("demo/story.txt"));
    std::string line;
    const char* presenters[] = {"Hamza", "Hamza", "Shivam", "Shivam", "Shivam", "Farhan", "Farhan", "Farhan"};
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line.rfind("#SCENE", 0) == 0) {
            DemoScene sc;
            sc.title = shortTitle(trim(line.substr(6)));
            const std::size_t n = st.scenes.size();
            sc.presenter = n < 8 ? presenters[n] : "All";
            st.scenes.push_back(sc);
        } else if (line.rfind("#SAY", 0) == 0) {
            if (!st.scenes.empty() && st.scenes.back().narration.empty()) st.scenes.back().narration = trim(line.substr(4));
        } else if (line[0] == '#') {
            continue;
        } else if (!st.scenes.empty()) {
            std::string cmd = line;
            const std::string first = upper(cmd.substr(0, cmd.find(' ')));
            if (first == "RUN" || first == "DEMO") continue;
            if (first == "PLAY") cmd = cmd.substr(0, cmd.rfind(' ')) + " 0";   // never freeze the window
            st.scenes.back().commands.push_back(cmd);
        }
    }
}

// Runs scenes until `upTo` has run (rebuilding the demo database when going back).
void runTo(App& app, int upTo) {
    DemoState& st = app.demo;
    if (upTo < st.ranUpTo) {
        delete app.demoDb;
        app.demoDb = new ChronoDB();
        st.ranUpTo = -1;
    }
    while (st.ranUpTo < upTo && st.ranUpTo + 1 < static_cast<int>(st.scenes.size())) {
        DemoScene& sc = st.scenes[static_cast<std::size_t>(st.ranUpTo + 1)];
        ChronoDB& db = *app.demoDb;
        const int h0 = db.versions().head();
        const std::size_t k0 = db.stats().liveKeys;
        int changing = 0;
        std::string highlight;
        for (std::size_t i = 0; i < sc.commands.size(); ++i) {
            const int before = db.versions().head();
            App::runLine(db, sc.commands[i]);
            const std::string first = upper(sc.commands[i].substr(0, sc.commands[i].find(' ')));
            if (db.versions().head() != before) {
                ++changing;
                highlight = (first == "SET" ? "set" : (first == "COMMIT" ? "commit" : (first == "UNDO" ? "undo" : (first == "REDO" ? "redo" : (first == "ROLLBACK" ? "rollback" : "change"))))) +
                            std::string(" \xE2\x86\x92 v") + std::to_string(db.versions().head());
            } else if (first == "TAMPER" || first == "VERIFY" || first == "DIFF" || first == "ABORT" || first == "HISTORY") {
                if (highlight.empty() || first == "TAMPER") highlight = (first == "ABORT" ? std::string("cancel \xE2\x86\x92 nothing") : capitalise(std::string(first == "TAMPER" ? "forge v3" : (first == "VERIFY" ? "verify all" : (first == "DIFF" ? "diff" : "history")))));
            }
        }
        const int h1 = db.versions().head();
        sc.before = "v" + std::to_string(h0) + " \xC2\xB7 " + std::to_string(k0) + (k0 == 1 ? " key" : " keys");
        sc.happens = highlight.empty() ? std::to_string(sc.commands.size()) + " commands" : highlight;
        if (changing > 1) sc.happens = std::to_string(changing) + " new versions";
        sc.result = h1 == h0 ? "head stays v" + std::to_string(h1) : "v" + std::to_string(h1) + " \xC2\xB7 " + std::to_string(db.stats().liveKeys) + " keys";
        ++st.ranUpTo;
    }
}

void go(App& app, int scene) {
    DemoState& st = app.demo;
    if (scene < 0 || scene >= static_cast<int>(st.scenes.size())) return;
    st.current = scene;
    st.sceneStarted = motion::now();
    runTo(app, scene);
}

void stageCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    DemoState& st = app.demo;
    glass::panel(dl, r.a, r.b, glass::Style::Dark, theme::R_CARD);
    const float x = r.a.x + 40.0f, right = r.b.x - 40.0f;
    const int total = static_cast<int>(st.scenes.size());
    if (total == 0) {
        ui::text(dl, f.regular, 16.0f, ImVec2(x, r.a.y + 60), theme::ON_DARK_MUTED, "demo/story.txt was not found: run the GUI from the project folder.");
        return;
    }
    const DemoScene& sc = st.scenes[static_cast<std::size_t>(st.current)];
    char counter[32];
    std::snprintf(counter, sizeof counter, "scene %02d / %02d", st.current + 1, total);
    ui::text(dl, f.ui, 15.0f, ImVec2(x, r.a.y + 46), theme::ON_DARK_MUTED, counter);
    const std::string presenter = "presenter \xC2\xB7 " + sc.presenter;
    const float pw = ui::textWidth(f.ui, 14.0f, presenter) + 28.0f;
    dl->AddRectFilled(ImVec2(right - pw, r.a.y + 38), ImVec2(right, r.a.y + 70), theme::DARK_INSET, 16.0f);
    ui::text(dl, f.ui, 14.0f, ImVec2(right - pw * 0.5f, r.a.y + 46), theme::ON_DARK, presenter, 0.5f);

    float titleSize = 76.0f;
    const std::string title = upper(sc.title);
    if (ui::textWidth(f.scene, titleSize, title) > right - x) titleSize = 76.0f * (right - x) / ui::textWidth(f.scene, 76.0f, title);
    ui::text(dl, f.scene, titleSize, ImVec2(x - 2, r.a.y + 92), theme::ON_DARK, title);
    ui::text(dl, f.regular, 19.0f, ImVec2(x, r.a.y + 196), theme::ON_DARK_MUTED, ui::ellipsize(f.regular, 19.0f, sc.narration, right - x));

    // before -> what happens -> result
    const float sy = r.a.y + 268.0f, sw = 190.0f, sh = 72.0f;
    const char* labels[] = {"before", "what happens", "result"};
    const std::string values[] = {sc.before, sc.happens, sc.result};
    for (int i = 0; i < 3; ++i) {
        const float sx = x + i * (sw + 40.0f);
        const bool mid = i == 1;
        if (mid) dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), theme::rgba(245, 245, 246, 1.0f), theme::R_INSET);
        else glass::panel(dl, ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), glass::Style::DarkInset, theme::R_INSET, 1.0f, false);
        ui::text(dl, f.ui, 13.0f, ImVec2(sx + 18, sy + 14), mid ? theme::MUTED : theme::ON_DARK_MUTED, labels[i]);
        ui::text(dl, f.semibold, 16.0f, ImVec2(sx + 18, sy + 36), mid ? theme::INK : theme::ON_DARK, ui::ellipsize(f.semibold, 16.0f, values[i], sw - 30));
        if (i < 2) ui::text(dl, f.ui, 16.0f, ImVec2(sx + sw + 20, sy + 26), theme::ON_DARK_MUTED, "\xE2\x86\x92", 0.5f);
    }

    // Player: prev / play / next + progress. Play advances one scene every 6 s.
    if (st.playing && motion::now() - st.sceneStarted > 6.0) {
        if (st.current + 1 < total) go(app, st.current + 1);
        else st.playing = false;
    }
    const float py = r.b.y - 70.0f;
    if (ui::roundButton("prev", ImVec2(x + 28, py), 56, fonts::icon::SKIP_BACK, ui::Tone::OnDark, st.current == 0)) go(app, st.current - 1);
    if (ui::roundButton("play", ImVec2(x + 110, py), 72, st.playing ? fonts::icon::PAUSE : fonts::icon::PLAY, ui::Tone::Light)) {
        st.playing = !st.playing;
        st.sceneStarted = motion::now();
    }
    if (ui::roundButton("next", ImVec2(x + 192, py), 56, fonts::icon::SKIP_FORWARD, ui::Tone::OnDark, st.current + 1 >= total)) go(app, st.current + 1);
    const float frac = static_cast<float>(st.current + 1) / static_cast<float>(total);
    ui::progress(dl, ImVec2(x + 252, py - 3), ImVec2(right, py + 3), motion::tween(ImGui::GetID("demobar"), frac, 1.0f), true);
}

void storyCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    DemoState& st = app.demo;
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 20.0f, right = r.b.x - 20.0f;
    ui::text(dl, f.title, 28.0f, ImVec2(x + 6, r.a.y + 24), theme::INK, "STORY");
    ui::text(dl, f.ui, 13.0f, ImVec2(right - 6, r.a.y + 36), theme::MUTED, "Who changed the mark?", 1.0f);
    float y = r.a.y + 76.0f;
    const float rowH = (r.b.y - 20.0f - y) / 8.0f;
    for (int i = 0; i < static_cast<int>(st.scenes.size()); ++i) {
        ImGui::PushID(i);
        const ImVec2 a(x, y), b(right, y + rowH - 6.0f);
        bool hov = false;
        if (ui::hit("scene", a, b, &hov)) go(app, i);
        const bool current = i == st.current, done = i < st.current;
        if (current) dl->AddRectFilled(a, b, theme::INK, (b.y - a.y) * 0.5f);
        else if (hov) dl->AddRectFilled(a, b, theme::rgba(18, 18, 20, 0.05f), (b.y - a.y) * 0.5f);
        const ImVec2 c(a.x + 24, (a.y + b.y) * 0.5f);
        char num[8];
        std::snprintf(num, sizeof num, "%02d", i + 1);
        dl->AddCircleFilled(c, 17.0f, current ? theme::WHITE : (done ? theme::INK : theme::rgba(18, 18, 20, 0.10f)), 32);
        ui::text(dl, f.ui, 13.0f, ImVec2(c.x, c.y - 8), current ? theme::INK : (done ? theme::WHITE : theme::FAINT), num, 0.5f);
        ui::text(dl, f.ui, 15.0f, ImVec2(a.x + 54, c.y - 9), current ? theme::WHITE : (done ? theme::TEXT : theme::FAINT),
                 ui::ellipsize(f.ui, 15.0f, st.scenes[static_cast<std::size_t>(i)].title, right - a.x - 70));
        ImGui::PopID();
        y += rowH;
    }
}

}  // namespace

float drawDemo(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    DemoState& st = app.demo;
    if (!st.loaded) {
        load(st);
        if (!st.scenes.empty()) go(app, st.startScene > 0 ? st.startScene : 0);
    }
    const float head = sectionHeader(app, origin, width, "05 \xC2\xB7 GUIDED DEMO", "WHO CHANGED THE MARK?");
    const std::string exitLabel = std::string(fonts::icon::X) + "  Exit demo";
    if (ui::pill("exit", ImVec2(origin.x + width - ui::pillWidth(exitLabel), origin.y + 34), exitLabel, ui::Tone::Light)) {
        st.playing = false;
        app.scrollTo(OVERVIEW);                 // the demo database and position are kept
        app.toast("demo paused at scene " + std::to_string(st.current + 1) + " (its own database is kept)");
    }
    const float G = theme::GAP, y0 = origin.y + head, H = 506.0f;
    int order = 0;
    auto place = [&](const char* id, const Rect& r, void (*draw)(App&, ImDrawList*, const Rect&)) {
        ImGui::PushID(id);
        motion::beginReveal(dl, ImGui::GetID("card"), r.a, r.b, app.viewTop, app.viewBottom, order++);
        draw(app, dl, r);
        motion::endReveal(dl);
        ImGui::PopID();
    };
    if (app.narrow) {
        place("stage", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + width, y0 + H)}, stageCard);
        place("story", Rect{ImVec2(origin.x, y0 + H + G), ImVec2(origin.x + width, y0 + 2 * H + G)}, storyCard);
        return head + 2 * H + G;
    }
    const float R = 322.0f;
    place("stage", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + width - R - G, y0 + H)}, stageCard);
    place("story", Rect{ImVec2(origin.x + width - R, y0), ImVec2(origin.x + width, y0 + H)}, storyCard);
    return head + H;
}

}  // namespace gui
