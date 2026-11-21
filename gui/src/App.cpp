#include "chronodb_gui/App.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "chronodb/Ansi.h"
#include "chronodb/CommandParser.h"
#include "chronodb/Suggest.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-02: the page frame, the sticky top bar (DESIGN_SPEC §7.1), toasts and the data loaders.

namespace gui {

namespace {

std::string initialsOf(const std::string& name) {
    std::string r;
    for (std::size_t i = 0; i < name.size() && r.size() < 2; ++i) {
        const char c = name[i];
        if ((i == 0 || name[i - 1] == '_' || name[i - 1] == ' ') && c != '_' && c != ' ') {
            r += static_cast<char>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
        }
    }
    return r.empty() ? "?" : r;
}

std::string upperFirstWord(const std::string& s) {
    std::string r = s;
    for (char& c : r) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return r;
}

// Commands that change data; the rest of story.txt (TREE, DIFF, TRACE, ...) only prints.
bool changesData(const std::string& line) {
    const std::string first = upperFirstWord(line.substr(0, line.find(' ')));
    const char* const keep[] = {"CLOCK", "AUTHOR", "SET", "DEL", "BEGIN", "COMMIT", "ABORT", "TAG", "UNDO", "REDO", "ROLLBACK"};
    for (const char* k : keep) if (first == k) return true;
    return false;
}

}  // namespace

App::App(bool startEmpty) {
    demoDb = new ChronoDB();
    hood.sandbox = new NodePool();
    if (!startEmpty) {
        // The state the design screens show: the story's data (scenes 1-7) without TAMPER and the print-only commands.
        std::ifstream in(projectFile("demo/story.txt"));
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            if (line.empty() || line[0] == '#') continue;
            if (changesData(line)) runLine(*db, line);
        }
        selectedKey = "25k-0799:DS";
    }
    db->setAuthor(author);
    fixSelection();
}

App::~App() {
    delete demoDb;
    delete hood.sandbox;
}

int App::view() const {
    const int head = db->versions().head();
    return selectedVersion >= 0 && selectedVersion <= head ? selectedVersion : head;
}

const AVLNode* App::rootOf(int v) const {
    return db->versions().exists(v) ? db->versions().rootOf(v) : nullptr;
}

std::string App::projectFile(const char* relative) {
    // gui/assets is compiled in as an absolute path; the project root is two folders up.
    std::string path = std::string(CHRONODB_GUI_ASSETS) + "/../../" + relative;
    std::ifstream probe(path);
    return probe ? path : std::string(relative);
}

void App::runLine(ChronoDB& target, const std::string& line) {
    Ansi ansi(false);
    CommandParser parser(target, ansi);
    std::ostringstream ignored;
    parser.execute(line, ignored);
}

void App::mark(const char* id, ImVec2 min, ImVec2 max) {
    marks.push_back(Mark{id, min, max});
}

bool App::findMark(const char* id, ImVec2& min, ImVec2& max) const {
    for (std::size_t i = marks.size(); i > 0; --i) {
        if (marks[i - 1].id == id) {
            min = marks[i - 1].a;
            max = marks[i - 1].b;
            return true;
        }
    }
    return false;
}

void App::toast(const std::string& text, bool ok) {
    toasts.push_back(Toast{text, ok, motion::now()});
    if (toasts.size() > 4) {                            // keep the newest 4
        DynamicArray<Toast> kept;
        for (std::size_t i = toasts.size() - 4; i < toasts.size(); ++i) kept.push_back(toasts[i]);
        toasts = kept;
    }
}

void App::report(const Status& st, const std::string& okText) {
    if (st.ok) toast(okText.empty() ? (st.message.empty() ? "Done" : st.message) : okText, true);
    else toast(st.message.empty() ? "Something went wrong" : st.message, false);
    fixSelection();
}

void App::fixSelection() {
    std::string ignored;
    if (!selectedKey.empty() && db->get(selectedKey, ignored)) return;
    DynamicArray<KeyValue> all;
    db->keys("", all);
    if (!all.empty() && selectedKey.empty()) selectedKey = all[0].key;
}

void App::scrollTo(int section) {
    if (section < 0 || section >= SECTION_COUNT) return;
    scrollTarget = section == OVERVIEW ? 0.0f : sectionTop[section] - (theme::TOPBAR_Y + theme::TOPBAR_H + 18.0f);
    if (scrollTarget < 0.0f) scrollTarget = 0.0f;
}

void App::loadSampleClass() {
    const char* const keys[] = {"25k-0801:DS", "25k-0580:DS", "25k-0799:DS", "25k-0612:DS",
                                "25k-0455:DS", "25k-0733:DS", "25k-0901:DS", "99k-0000:DS"};
    const char* const marks[] = {"78", "91", "66", "84", "59", "72", "88", "50"};
    int added = 0;
    for (int i = 0; i < 8; ++i) if (db->set(keys[i], marks[i]).ok) ++added;
    toast(std::to_string(added) + (added == 1 ? " mark" : " marks") + (txnOpen ? " staged" : " added: one version each"), true);
    if (selectedKey.empty()) selectedKey = keys[2];
}

void App::addRandom(int count) {
    // Our own xorshift generator (no <random> in GUI code); keys look like roll numbers.
    static unsigned state = 2463534242u;
    int done = 0;
    for (int i = 0; i < count; ++i) {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        char key[32];
        std::snprintf(key, sizeof key, "%02uk-%04u:%s", 20 + state % 6, (state >> 8) % 10000, (state >> 3) % 2 ? "DS" : "OOP");
        if (db->set(key, std::to_string(35 + (state >> 4) % 66)).ok) ++done;
    }
    toast(std::to_string(done) + " random marks " + (txnOpen ? "staged" : "added"), true);
}

// ---------------------------------------------------------------- frame

void App::frame(float width, float height) {
    motion::beginFrame(ImGui::GetTime());
    narrow = width < theme::STACK_BELOW;
    marks.clear();
    glass::background(ImGui::GetBackgroundDrawList(), ImVec2(0, 0), ImVec2(width, height), ImGui::GetTime());
    if (tour.active()) tour.update(*this);
    else handleKeyboard();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::Begin("##page", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground |
                                        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);
    // Smooth scroll toward the target (8.4% of the distance per frame); the mouse wheel cancels it.
    if (forceScrollY >= 0.0f) {
        ImGui::SetScrollY(forceScrollY);
    } else if (forceScrollSection >= 0 && sectionTop[SECTION_COUNT - 1] > 0.0f) {
        ImGui::SetScrollY(forceScrollSection == OVERVIEW ? 0.0f : sectionTop[forceScrollSection] - (theme::TOPBAR_Y + theme::TOPBAR_H + 18.0f));
    } else if (scrollTarget >= 0.0f) {
        const float cur = ImGui::GetScrollY();
        if (ImGui::GetIO().MouseWheel != 0.0f) scrollTarget = -1.0f;
        else {
            const float target = scrollTarget > ImGui::GetScrollMaxY() ? ImGui::GetScrollMaxY() : scrollTarget;
            const float next = cur + (target - cur) * 0.084f;   // 12% in the spec, 30% calmer on request
            ImGui::SetScrollY(next);
            if (next - target < 1.0f && target - next < 1.0f) scrollTarget = -1.0f;
        }
    }
    const ImVec2 winPos = ImGui::GetWindowPos();
    const float scrollY = ImGui::GetScrollY();
    viewTop = 0.0f;
    viewBottom = height;

    const float pageW = width < theme::PAGE_MAX ? width : theme::PAGE_MAX;
    const float x0 = (width - pageW) * 0.5f + theme::SIDE_PAD;
    const float cw = pageW - 2.0f * theme::SIDE_PAD;
    const float origin = winPos.y - scrollY;
    float y = origin + theme::TOPBAR_Y + theme::TOPBAR_H + 22.0f;

    typedef float (*Draw)(App&, ImVec2, float);
    const Draw sections[SECTION_COUNT] = {drawOverview, drawTimeTravel, drawHood, drawIntegrity, drawDemo};
    for (int i = 0; i < SECTION_COUNT; ++i) {
        sectionTop[i] = y - origin;
        ImGui::PushID(i);
        y += sections[i](*this, ImVec2(x0, y), cw) + theme::SECTION_GAP;
        ImGui::PopID();
    }
    y += drawFooter(*this, ImVec2(x0, y), cw);
    ImGui::SetCursorScreenPos(ImVec2(x0, y));
    ImGui::Dummy(ImVec2(cw, 24.0f));
    ImGui::End();

    drawTopBar(width);
    if (tour.active()) tour.draw(*this, width, height);
    drawToasts(width, height);
}

void App::handleKeyboard() {
    // GUI-08: Cmd/Ctrl+Z undo, Cmd/Ctrl+Shift+Z redo, Cmd/Ctrl+F search, 1-5 jump to a section.
    // Ignored while a text field has focus, so typing "1" in a roll number never scrolls the page.
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput) return;
    const bool cmd = io.KeyCtrl || io.KeySuper;
    if (cmd && ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
        if (txnOpen) report(Status{false, "finish the transaction first"});
        else report(io.KeyShift ? db->redo() : db->undo());
    }
    if (cmd && ImGui::IsKeyPressed(ImGuiKey_F, false)) openSearch = true;
    if (!cmd) {
        const ImGuiKey keys[] = {ImGuiKey_1, ImGuiKey_2, ImGuiKey_3, ImGuiKey_4, ImGuiKey_5};
        for (int i = 0; i < SECTION_COUNT; ++i) if (ImGui::IsKeyPressed(keys[i], false)) scrollTo(i);
    }
}

// ---------------------------------------------------------------- top bar (§7.1)

void App::drawTopBar(float width) {
    const fonts::Set& f = fonts::get();
    const float pageW = width < theme::PAGE_MAX ? width : theme::PAGE_MAX;
    const float x0 = (width - pageW) * 0.5f + theme::SIDE_PAD;
    const float cw = pageW - 2.0f * theme::SIDE_PAD;
    const ImVec2 a(x0, theme::TOPBAR_Y), b(x0 + cw, theme::TOPBAR_Y + theme::TOPBAR_H);

    ImGui::SetNextWindowPos(ImVec2(a.x - 20, 0));
    ImGui::SetNextWindowSize(ImVec2(cw + 40, theme::TOPBAR_Y + theme::TOPBAR_H + 30));
    ImGui::Begin("##topbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                                          ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    glass::panel(dl, a, b, glass::Style::Light, theme::TOPBAR_H * 0.5f);
    dl->AddRectFilled(a, b, theme::rgba(236, 236, 238, 0.62f), theme::TOPBAR_H * 0.5f);   // denser glass: the page scrolls under it
    const float cy = (a.y + b.y) * 0.5f;

    // Brand: click = scroll to top.
    float x = a.x + 24.0f;
    ui::text(dl, f.title, 27.0f, ImVec2(x, cy - 18.0f), theme::INK, "CHRONODB.");
    const float brandW = ui::textWidth(f.title, 27.0f, "CHRONODB.");
    if (ui::hit("brand", ImVec2(x, cy - 20), ImVec2(x + brandW, cy + 20))) scrollTo(OVERVIEW);
    x += brandW + 22.0f;

    // Navigation.
    if (ui::roundButton("nav_grid", ImVec2(x + 23, cy), 46, fonts::icon::LAYOUT_GRID, ui::Tone::Ink)) scrollTo(OVERVIEW);
    x += 54.0f;
    {
        // The clearest entry point: a labelled pill that starts the big-screen guided tour.
        char secs[16];
        std::snprintf(secs, sizeof secs, "%d s", static_cast<int>(Tour::totalSeconds() + 0.5f));
        const std::string label = std::string(fonts::icon::PLAY) + "  Watch the demo \xC2\xB7 " + secs;
        if (ui::pill("watch_demo", ImVec2(x, cy - 22), label, ui::Tone::Light) && !tour.active()) tour.start(*this);
        mark("demo_btn", ImVec2(x, cy - 22), ImVec2(x + ui::pillWidth(label), cy + 22));
        x += ui::pillWidth(label) + 10.0f;
    }
    const char* icons[] = {fonts::icon::CLOCK, fonts::icon::NETWORK, fonts::icon::SHIELD_CHECK, fonts::icon::PLAY};
    const int targets[] = {TIME_TRAVEL, HOOD, INTEGRITY, DEMO};
    for (int i = 0; i < 4; ++i) {
        ImGui::PushID(i);
        if (ui::roundButton("nav", ImVec2(x + 23, cy), 46, icons[i], ui::Tone::Ink)) scrollTo(targets[i]);
        ImGui::PopID();
        x += 54.0f;
    }

    // Right side: search, undo, redo, author.
    float rx = b.x - 24.0f - 23.0f;
    const ImVec2 avatarC(rx, cy);
    bool avatarHover = false;
    if (ui::hit("author", ImVec2(rx - 23, cy - 23), ImVec2(rx + 23, cy + 23), &avatarHover)) ui::openPopover("author_pop");
    ui::avatar(dl, ImVec2(avatarC.x, avatarC.y - (avatarHover ? 2.0f : 0.0f)), 46, initialsOf(author), false);
    rx -= 54.0f;
    const bool canRedo = db->canRedo() && !txnOpen, canUndo = db->canUndo() && !txnOpen;
    if (ui::roundButton("redo", ImVec2(rx, cy), 46, fonts::icon::REDO, canRedo ? ui::Tone::Ink : ui::Tone::Light)) {
        report(db->redo());
    }
    rx -= 54.0f;
    mark("undo", ImVec2(rx - 23, cy - 23), ImVec2(rx + 23, cy + 23));
    if (ui::roundButton("undo", ImVec2(rx, cy), 46, fonts::icon::UNDO, canUndo ? ui::Tone::Ink : ui::Tone::Light)) {
        report(txnOpen ? Status{false, "finish the transaction first"} : db->undo());
    }
    rx -= 54.0f;
    if (ui::roundButton("search", ImVec2(rx, cy), 46, fonts::icon::SEARCH, ui::Tone::Ink) || openSearch) {
        openSearch = false;
        ui::openPopover("search_pop");
    }
    const float statsRight = rx - 23.0f - 22.0f;

    // Live stats with count-up, laid out between the navigation and the buttons.
    const StatsReport s = db->stats();
    char memory[32];
    const float ratio = s.nodesAllocated == 0 ? 0.0f : static_cast<float>(s.copyEverythingNodes) / static_cast<float>(s.nodesAllocated);
    struct Stat { const char* l1; const char* l2; float value; bool ratio; };
    const Stat stats[] = {{"Versions", "saved", static_cast<float>(s.versions), false},
                          {"Live", "keys", static_cast<float>(s.liveKeys), false},
                          {"Tree", "nodes", static_cast<float>(s.nodesAllocated), false},
                          {"Memory", "saved", ratio, true}};
    const int shown = narrow ? 2 : 4;
    const float available = statsRight - (x + 10.0f);
    const float each = available / static_cast<float>(shown);
    float sx = x + 10.0f;
    for (int i = 0; i < shown; ++i) {
        dl->AddLine(ImVec2(sx, cy - 20), ImVec2(sx, cy + 20), theme::rgba(18, 18, 20, 0.10f), 1.0f);
        ui::text(dl, f.ui, 13.0f, ImVec2(sx + 16, cy - 16), theme::MUTED, stats[i].l1);
        ui::text(dl, f.ui, 13.0f, ImVec2(sx + 16, cy + 0), theme::MUTED, stats[i].l2);
        const float v = motion::countUp(ImGui::GetID(stats[i].l1), stats[i].value);
        if (stats[i].ratio && stats[i].value <= 0.0f) std::snprintf(memory, sizeof memory, "\xE2\x80\x93");
        else if (stats[i].ratio) std::snprintf(memory, sizeof memory, "%.1f\xC3\x97", static_cast<double>(v));
        else std::snprintf(memory, sizeof memory, "%d", static_cast<int>(v + 0.5f));
        const float lw = ui::textWidth(f.ui, 13.0f, stats[i].l1) > ui::textWidth(f.ui, 13.0f, stats[i].l2)
                             ? ui::textWidth(f.ui, 13.0f, stats[i].l1) : ui::textWidth(f.ui, 13.0f, stats[i].l2);
        ui::text(dl, f.num, 30.0f, ImVec2(sx + 16 + lw + 12, cy - 18), theme::INK, memory);
        sx += each;
    }

    // Search popover (§7.1): prefix search with KEYS; nothing found -> "did you mean" by edit distance.
    if (ui::beginPopover("search_pop", ImVec2(rx - 300, b.y + 10), ImVec2(340, 330))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        ui::text(pd, f.semibold, 17.0f, ImGui::GetCursorScreenPos(), theme::TEXT, "Find a key");
        ImGui::Dummy(ImVec2(0, 28));
        ImGui::SetNextItemWidth(304);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint("##q", "type a prefix, e.g. 25k-07", searchBuffer, sizeof searchBuffer);
        DynamicArray<KeyValue> found;
        db->keys(searchBuffer, found);
        ImGui::Dummy(ImVec2(0, 4));
        if (found.empty() && searchBuffer[0] != '\0') {
            DynamicArray<KeyValue> all;
            db->keys("", all);
            std::size_t best = 1000;
            std::string guess;
            for (std::size_t i = 0; i < all.size(); ++i) {
                const std::size_t d = suggest::editDistance(searchBuffer, all[i].key.substr(0, std::string(searchBuffer).size()));
                if (d < best) { best = d; guess = all[i].key; }
            }
            if (!guess.empty() && best <= 2) {
                const ImVec2 p = ImGui::GetCursorScreenPos();
                ui::text(pd, f.ui, 14.0f, p, theme::MUTED, "No match. Did you mean");
                if (ui::chip("guess", ImVec2(p.x, p.y + 24), guess, true)) {
                    selectedKey = guess;
                    ImGui::CloseCurrentPopup();
                }
            } else {
                ui::text(pd, f.ui, 14.0f, ImGui::GetCursorScreenPos(), theme::MUTED, "No key starts with that.");
            }
        } else {
            for (std::size_t i = 0; i < found.size() && i < 7; ++i) {
                const ImVec2 p = ImGui::GetCursorScreenPos();
                ImGui::PushID(static_cast<int>(i));
                bool hovered = false;
                if (ui::hit("row", p, ImVec2(p.x + 304, p.y + 32), &hovered)) {
                    selectedKey = found[i].key;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
                pd->AddRectFilled(p, ImVec2(p.x + 304, p.y + 32), theme::rgba(18, 18, 20, hovered ? 0.07f : 0.03f), 12);
                ui::text(pd, f.ui, 14.0f, ImVec2(p.x + 12, p.y + 8), theme::TEXT, found[i].key);
                ui::text(pd, f.ui, 14.0f, ImVec2(p.x + 292, p.y + 8), theme::MUTED, found[i].value, 1.0f);
                ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 36));
            }
            if (found.size() > 7) ImGui::TextDisabled("+ %d more", static_cast<int>(found.size() - 7));
        }
        ui::endPopover();
    }

    // Author popover.
    if (ui::beginPopover("author_pop", ImVec2(b.x - 250, b.y + 10), ImVec2(250, 236))) {
        ImDrawList* pd = ImGui::GetWindowDrawList();
        ui::text(pd, f.semibold, 17.0f, ImGui::GetCursorScreenPos(), theme::TEXT, "Who is typing?");
        ImGui::Dummy(ImVec2(0, 30));
        const char* names[] = {"clerk_ali", "prof_khan", "night_user"};
        for (int i = 0; i < 3; ++i) {
            ImGui::PushID(i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            if (ui::chip("name", p, names[i], author == names[i])) {
                author = names[i];
                db->setAuthor(author);
                toast("author = " + author);
            }
            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 38));
            ImGui::PopID();
        }
        ImGui::SetNextItemWidth(150);
        ImGui::InputTextWithHint("##custom", "custom name", authorBuffer, sizeof authorBuffer);
        ImGui::SameLine();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ui::pill("set_author", ImVec2(p.x, p.y), "Set", ui::Tone::Ink, false) && authorBuffer[0] != '\0') {
            author = authorBuffer;
            db->setAuthor(author);
            toast("author = " + author);
            authorBuffer[0] = '\0';
        }
        ui::endPopover();
    }
    ImGui::End();
}

void App::drawToasts(float width, float height) {
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const double now = motion::now();
    DynamicArray<Toast> alive;
    for (std::size_t i = 0; i < toasts.size(); ++i) if (now - toasts[i].born < 3.0) alive.push_back(toasts[i]);
    toasts = alive;
    float y = tour.active() ? height - 28.0f - 168.0f - 18.0f : height - 28.0f;   // above the tour caption
    for (std::size_t i = toasts.size(); i > 0; --i) {
        const Toast& t = toasts[i - 1];
        const float age = static_cast<float>(now - t.born);
        const float alpha = age < 0.25f ? age / 0.25f : (age > 2.6f ? (3.0f - age) / 0.4f : 1.0f);
        const std::string text = std::string(t.ok ? fonts::icon::CHECK : fonts::icon::X) + "  " + t.text;
        const float w = ui::textWidth(f.ui, 14.0f, text) + 40.0f;
        const ImVec2 a((width - w) * 0.5f, y - 44.0f), b((width + w) * 0.5f, y);
        glass::panel(dl, a, b, t.ok ? glass::Style::Dark : glass::Style::Solid, 22.0f, alpha);
        ui::text(dl, f.ui, 14.0f, ImVec2(width * 0.5f, a.y + 14.0f), theme::fade(t.ok ? theme::ON_DARK : theme::INK, alpha), text, 0.5f);
        y -= 52.0f;
    }
}

}  // namespace gui
