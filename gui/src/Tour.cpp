#include "chronodb_gui/Tour.h"

#include <cmath>
#include <cstdio>

#include "chronodb/ChronoDB.h"
#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// The "Watch the demo" tour. Each step: a section to scroll to, a control to spotlight, a caption, a length, and an
// action that uses exactly the same facade calls as the button it explains. Total about 48 s.

namespace gui {

namespace {

void none(App&) {}

void addFirst(App& app) {
    app.report(app.db->set("25k-0799:DS", "66"), "v1 created: 25k-0799:DS = 66");
    app.selectedKey = "25k-0799:DS";
}

void loadClass(App& app) {
    app.loadSampleClass();
    app.selectedKey = "25k-0799:DS";
}

void groupStart(App& app) {
    app.txnOpen = app.db->begin().ok;
    app.db->set("25k-0455:DS", "64");
    app.db->set("99k-0000:DS", "0");
}

void groupCommit(App& app) {
    app.report(app.db->commit("re-checked marks"));
    app.txnOpen = false;
}

void lateNight(App& app) {
    long long t = 0;
    Clock::parse("2026-11-20 23:47", t);
    app.db->clock().setFixed(t);
    app.db->setAuthor("night_user");
    app.db->begin();
    app.db->set("25k-0799:DS", "96");
    app.report(app.db->commit("fix typo"), "night_user: 25k-0799 66 \xE2\x86\x92 96 \"fix typo\"");
    app.db->setAuthor(app.author);
    app.selectedKey = "25k-0799:DS";
}

void scrubBack(App& app) {
    app.selectedVersion = 1;
}

void jumpTime(App& app) {
    app.selectedVersion = -1;
    app.timeTravel.jumpChoice = 2;
    timeJump(app, "2026-11-20 18:00", true);
}

void compare(App& app) {
    app.selectedVersion = -1;
    app.timeTravel.compareFrom = 9;
    app.timeTravel.compareTo = app.db->versions().head();
}

void blame(App& app) {
    ChangeEvent ev{0, "", false, ""};
    VersionInfo info{nullptr, "", "", 0, 0, 0, -1, 0, 0};
    if (app.db->blame("25k-0799:DS", ev, info).ok) {
        app.toast("Blame: v" + std::to_string(ev.version) + " by " + info.author + " \xE2\x80\x94 \"" + info.message + "\"");
    }
}

void insertAnimation(App& app) {
    app.hood.speed = 2;
    app.hood.startPreview = "PRESET";
    app.hood.startStep = -1;
}

void forgeAndVerify(App& app) {
    app.hood.steps.clear();
    app.hood.playing = false;
    integrityVerify(app, true);
}

void undo(App& app) {
    app.report(app.db->undo());
}

struct Step {
    const char* title;
    const char* text;
    int section;          // -1 = stay
    const char* spot;     // App::mark id ("" = none)
    float seconds;
    void (*action)(App&);
};

const Step STEPS[] = {
    {"Welcome to ChronoDB", "A database that never forgets: every change is kept as a new version. This tour uses its own empty database, so your data comes back when it ends.", OVERVIEW, "hero", 3.0f, none},
    {"1 \xC2\xB7 Add a mark", "Click + Add key, type the roll number, pick the subject and the mark. Saving creates version v1: one new node in the tree.", OVERVIEW, "add_key", 3.5f, addFirst},
    {"2 \xC2\xB7 Load a whole class", "The layers button adds 8 sample marks, one version each. The AVL tree on the stage rebalances itself as it grows.", OVERVIEW, "sample", 3.5f, loadClass},
    {"3 \xC2\xB7 Every change is a version", "The version list shows who changed what and when. Restore on any card brings that state back as a new version.", OVERVIEW, "version_list", 2.5f, none},
    {"4 \xC2\xB7 Group changes", "The link button starts a transaction: two corrections are staged, nothing is saved yet. The counter shows what is waiting.", OVERVIEW, "toolbar", 3.0f, groupStart},
    {"5 \xC2\xB7 Commit as one version", "Commit applies both corrections at once: exactly one new version. Cancel would have changed nothing.", OVERVIEW, "version_list", 2.5f, groupCommit},
    {"6 \xC2\xB7 A suspicious late-night edit", "At 23:47 night_user changes 25k-0799 from 66 to 96, \"fix typo\". The key card shows the change and who made it.", OVERVIEW, "key_card", 3.5f, lateNight},
    {"7 \xC2\xB7 Scrub back in time", "Drag the scrubber under the tree to view any old version. Here: v1, when only one mark existed.", OVERVIEW, "scrubber", 3.0f, scrubBack},
    {"8 \xC2\xB7 Jump to a clock time", "Pick 18:00: a binary search over the version times finds the version that was current then (v10), in a few steps.", TIME_TRAVEL, "jump", 3.5f, jumpTime},
    {"9 \xC2\xB7 See exactly what changed", "What changed compares two versions: the two corrections and the late-night edit, with old \xE2\x86\x92 new values.", TIME_TRAVEL, "changes", 3.0f, compare},
    {"10 \xC2\xB7 Find who did it", "The key timeline shows every value 25k-0799 has held; Blame names the last person who changed it.", TIME_TRAVEL, "timeline", 2.5f, blame},
    {"11 \xC2\xB7 Watch path copying", "Try an insert replays an insert step by step on a sandbox: only the path is copied, everything else is shared, a rotation rebalances.", HOOD, "hood_tree", 5.5f, insertAnimation},
    {"12 \xC2\xB7 Catch a forged version", "Forge v3 secretly rewrites an old mark. Verify re-checks every seal and stops at v3: history is tamper-evident.", INTEGRITY, "seal_chain", 4.0f, forgeAndVerify},
    {"13 \xC2\xB7 Undo is instant", "Undo (top bar, or Cmd+Z) moves the head back in O(1): no data is copied, a new version just points at the old tree.", OVERVIEW, "undo", 2.5f, undo},
    {"Your turn", "Exit to get your own data back. Scroll down for the full story in Guided Demo, or press Watch the demo again.", OVERVIEW, "demo_btn", 3.0f, none},
};
const int STEP_COUNT = static_cast<int>(sizeof(STEPS) / sizeof(STEPS[0]));

void resetPage(App& app) {
    app.selectedKey.clear();
    app.selectedVersion = -1;
    app.txnOpen = false;
    app.timeTravel = TimeTravelState();
    app.hood.steps.clear();
    app.hood.playing = false;
    app.hood.speed = 1;
    app.hood.startPreview.clear();
    app.hood.tree.reset();
    app.integrity = IntegrityState();
    app.overview.heroTree.reset();
    app.overview.miniTree.reset();
    app.overview.fullScreen = false;
}

}  // namespace

int Tour::stepCount() {
    return STEP_COUNT;
}

float Tour::totalSeconds() {
    float total = 0.0f;
    for (const Step& s : STEPS) total += s.seconds;
    return total;
}

void Tour::start(App& app) {
    if (running) return;
    tourDb = new ChronoDB();
    long long t = 0;
    Clock::parse("2026-11-20 09:00", t);
    tourDb->clock().setFixed(t);
    tourDb->setAuthor(app.author);
    savedKey = app.selectedKey;          // restored when the tour ends
    app.db = tourDb;
    resetPage(app);
    app.windowRequest = 1;               // big screen
    running = true;
    paused = false;
    step = 0;
    stepStart = motion::now();
    pausedFor = 0.0;
    actionDone = false;
}

void Tour::startAt(App& app, int target) {
    start(app);
    if (target >= STEP_COUNT) target = STEP_COUNT - 1;
    for (int i = 0; i < target; ++i) runAction(app, i);
    step = target < 0 ? 0 : target;
    actionDone = false;
    app.forceScrollSection = STEPS[step].section;
}

void Tour::stop(App& app) {
    if (!running) return;
    running = false;
    if (app.txnOpen) app.db->abort();
    resetPage(app);
    app.db = &app.userDb;
    delete tourDb;
    tourDb = nullptr;
    app.selectedKey = savedKey;
    app.fixSelection();
    app.windowRequest = 2;
    app.scrollTo(OVERVIEW);
    app.toast("Tour finished: your own data is back");
}

void Tour::runAction(App& app, int index) {
    STEPS[index].action(app);
}

void Tour::update(App& app) {
    if (!running) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { stop(app); return; }
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
        paused = !paused;
        if (paused) pausedFor = motion::now() - stepStart;
        else stepStart = motion::now() - pausedFor;
    }
    if (!actionDone) {
        actionDone = true;
        runAction(app, step);
        if (app.forceScrollSection < 0 && STEPS[step].section >= 0) app.scrollTo(STEPS[step].section);
    }
    if (paused) return;
    if (motion::now() - stepStart > STEPS[step].seconds) {
        if (step + 1 >= STEP_COUNT) { stop(app); return; }
        ++step;
        stepStart = motion::now();
        actionDone = false;
    }
}

void Tour::draw(App& app, float width, float height) {
    if (!running) return;
    const fonts::Set& f = fonts::get();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::SetNextWindowFocus();
    ImGui::Begin("##tour", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const Step& s = STEPS[step];

    // Spotlight: dim everything except the control being explained, ring it.
    ImVec2 a, b;
    if (s.spot[0] != '\0' && app.findMark(s.spot, a, b)) {
        a = ImVec2(a.x - 10, a.y - 10);
        b = ImVec2(b.x + 10, b.y + 10);
        const ImU32 dim = theme::rgba(10, 10, 12, 0.42f);
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(width, a.y), dim);
        dl->AddRectFilled(ImVec2(0, b.y), ImVec2(width, height), dim);
        dl->AddRectFilled(ImVec2(0, a.y), ImVec2(a.x, b.y), dim);
        dl->AddRectFilled(ImVec2(b.x, a.y), ImVec2(width, b.y), dim);
        const float pulse = 0.6f + 0.4f * static_cast<float>(0.5 + 0.5 * std::sin(motion::now() * 4.0));
        dl->AddRect(a, b, theme::rgba(255, 255, 255, pulse), 26.0f, 0, 3.0f);
    } else {
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(width, height), theme::rgba(10, 10, 12, 0.25f));
    }

    // Caption panel (big, bottom centre).
    const float pw = width - 80.0f < 1040.0f ? width - 80.0f : 1040.0f, ph = 168.0f;
    const ImVec2 pa((width - pw) * 0.5f, height - ph - 28.0f), pb(pa.x + pw, pa.y + ph);
    glass::panel(dl, pa, pb, glass::Style::Dark, 30.0f);
    dl->AddRectFilled(pa, pb, theme::rgba(10, 10, 12, 0.55f), 30.0f);
    char counter[48];
    std::snprintf(counter, sizeof counter, "step %d of %d  \xC2\xB7  %s", step + 1, STEP_COUNT, paused ? "paused (space)" : "esc to exit");
    ui::text(dl, f.ui, 13.0f, ImVec2(pa.x + 32, pa.y + 24), theme::ON_DARK_MUTED, counter);
    ui::text(dl, f.titleL, 34.0f, ImVec2(pa.x + 30, pa.y + 44), theme::ON_DARK, s.title);
    dl->AddText(f.regular, 17.0f, ImVec2(pa.x + 32, pa.y + 96), theme::ON_DARK_MUTED, s.text, nullptr, pw - 300.0f);

    // Controls: pause/play, next, exit.
    const float cy = pa.y + 70.0f;
    if (ui::roundButton("tour_play", ImVec2(pb.x - 210, cy), 56, paused ? fonts::icon::PLAY : fonts::icon::PAUSE, ui::Tone::Light)) {
        paused = !paused;
        if (paused) pausedFor = motion::now() - stepStart;
        else stepStart = motion::now() - pausedFor;
    }
    if (ui::roundButton("tour_next", ImVec2(pb.x - 140, cy), 46, fonts::icon::SKIP_FORWARD, ui::Tone::OnDark)) {
        if (step + 1 >= STEP_COUNT) stop(app);
        else { ++step; stepStart = motion::now(); actionDone = false; paused = false; }
    }
    if (running && ui::roundButton("tour_exit", ImVec2(pb.x - 76, cy), 46, fonts::icon::X, ui::Tone::OnDark)) stop(app);

    // Overall progress.
    float done = 0.0f;
    for (int i = 0; i < step; ++i) done += STEPS[i].seconds;
    const float inStep = paused ? static_cast<float>(pausedFor) : static_cast<float>(motion::now() - stepStart);
    done += inStep < s.seconds ? inStep : s.seconds;
    ui::progress(dl, ImVec2(pa.x + 32, pb.y - 22), ImVec2(pb.x - 32, pb.y - 17), done / totalSeconds(), true);
    ImGui::End();
}

}  // namespace gui
