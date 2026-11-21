#pragma once
// App — the whole one-page GUI (GUI-02). Owns the main ChronoDB, the demo ChronoDB and the UI state; draws the
// background, the scrolling page with its five sections, the sticky top bar, popovers and toasts.
// The GUI only CALLS the ChronoDB facade; it never keeps its own copy of the data.

#include <string>

#include "imgui.h"

#include "chronodb/ChronoDB.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/NodePool.h"
#include "chronodb_gui/Sections.h"
#include "chronodb_gui/Tour.h"

namespace gui {

enum Section { OVERVIEW = 0, TIME_TRAVEL, HOOD, INTEGRITY, DEMO, SECTION_COUNT };

struct Toast {
    std::string text;
    bool ok;
    double born;
};

class App {
public:
    /// startEmpty = false loads the story's sample data (the state the design screens show).
    explicit App(bool startEmpty);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    /// Draws one frame of the whole UI into a window of the given logical size.
    void frame(float width, float height);

    // ---- shared state used by the sections ----
    ChronoDB userDb;                   // the user's database
    ChronoDB* db = &userDb;            // the database every section shows (the tour swaps in its own)
    ChronoDB* demoDb = nullptr;        // the Guided Demo's own database (recreated on restart)
    std::string selectedKey;           // "" = none
    int selectedVersion = -1;          // -1 = follow the head
    bool txnOpen = false;              // "Group changes" toggle (BEGIN ... COMMIT/ABORT)
    std::string author = "clerk_ali";
    float viewTop = 0.0f, viewBottom = 0.0f;   // visible page area in screen coordinates (scroll reveal)
    bool narrow = false;               // window narrower than 1180 px: grids stack (§8)
    float sectionTop[SECTION_COUNT] = {0, 0, 0, 0, 0};

    Tour tour;                         // "Watch the demo" guided tour
    int windowRequest = 0;             // 1 = maximise, 2 = restore (main_gui applies it to the GLFW window)

    /// Spotlight registry: sections report where their key controls are each frame (the tour rings them). O(1) / O(m).
    void mark(const char* id, ImVec2 min, ImVec2 max);
    bool findMark(const char* id, ImVec2& min, ImVec2& max) const;

    OverviewState overview;
    TimeTravelState timeTravel;
    HoodState hood;
    IntegrityState integrity;
    DemoState demo;

    /// Version shown by the page: the selected one, or the head. O(1).
    int view() const;
    /// Root of version v. O(1).
    const AVLNode* rootOf(int v) const;
    /// Shows a toast for a Status (green tick text / cross text, no colour). O(1).
    void report(const Status& st, const std::string& okText = "");
    void toast(const std::string& text, bool ok = true);
    /// Smooth-scrolls the page to a section (§6: 12% of the distance per frame).
    void scrollTo(int section);
    /// Runs one console command line on a database (used for sample data and the demo). Output is discarded.
    static void runLine(ChronoDB& target, const std::string& line);
    /// Path of a project file (e.g. "demo/story.txt"), found from the compiled-in assets folder. O(1).
    static std::string projectFile(const char* relative);
    /// Keeps selectedKey valid after the data changed (first live key if it vanished). O(k).
    void fixSelection();
    /// Data loaders for the toolbar.
    void loadSampleClass();
    void addRandom(int count);

    // ---- screenshot support (main_gui --screenshot) ----
    int forceScrollSection = -1;       // jump instantly to this section (no animation)
    float forceScrollY = -1.0f;        // or to this scroll offset in pixels
    bool instantReveal = false;        // skip the reveal animation

private:
    void drawTopBar(float width);
    void drawToasts(float width, float height);
    void handleKeyboard();

    struct Mark {
        std::string id;
        ImVec2 a, b;
    };
    DynamicArray<Mark> marks;
    DynamicArray<Toast> toasts;
    float scrollTarget = -1.0f;
    bool openSearch = false;           // Cmd/Ctrl+F asks the top bar to open the search popover
    char searchBuffer[64] = "";
    char authorBuffer[32] = "";
};

}  // namespace gui
