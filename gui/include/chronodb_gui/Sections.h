#pragma once
// Sections — the five parts of the one-page GUI (GUI-02..07, DESIGN_SPEC §7). Each draw function lays out its cards
// from `origin` across `width` and returns the height it used. State that must survive between frames lives in the
// structs below (inside App), never in the database.

#include <string>

#include "imgui.h"

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/NodePool.h"
#include "chronodb/Trace.h"
#include "chronodb_gui/TreeView.h"

namespace gui {

class App;

/// Section eyebrow + big title + optional right-hand content; returns the height used (about 112). O(1).
float sectionHeader(App& app, ImVec2 origin, float width, const char* eyebrow, const char* title);

// ---------------------------------------------------------------- 7.2 Overview
struct OverviewState {
    int keySegment = 1;                 // Key / Selected / vN
    char rollBuffer[32] = "25k-0123";   // Add key popover
    int subject = 0;                    // DS / OOP / COAL / DISCRETE
    int mark = 75;
    char editBuffer[64] = "";
    int versionFilter = 0;              // all / by author / tagged
    TreeView heroTree;
    TreeView miniTree;
    bool fullScreen = false;
};
float drawOverview(App& app, ImVec2 origin, float width);

// ---------------------------------------------------------------- 7.3 Time Travel
struct TimeTravelState {
    int jumpChoice = 2;                 // index into the time chips
    char customTime[24] = "2026-11-20 18:00";
    int compareFrom = -1, compareTo = -1;   // -1 = defaults (tag/previous -> selected)
    int lastResult = -1;
    int steps = 0;
    DynamicArray<int> probes;           // binary-search midpoints, for the dot strip
    bool autoJumped = false;            // the default chip runs once on first draw (without selecting)
};
float drawTimeTravel(App& app, ImVec2 origin, float width);
/// Runs a time jump exactly like a time chip does (the tour uses it). O(log V).
void timeJump(App& app, const std::string& when, bool select);

// ---------------------------------------------------------------- 7.4 Under the Hood
/// Records every core TraceEvent of one sandbox insert, so the step player can replay it.
class RecordingSink : public TraceSink {
public:
    void on(const TraceEvent& event) override { events.push_back(event); }
    DynamicArray<TraceEvent> events;
};
struct HoodStep {                        // one frame of the step player
    std::string caption;
    const AVLNode* root;                // tree to show at this step
    std::string ring, imbalance;
};
struct HoodState {
    int compareMode = 1;                // v8 / v9 vs v8 / head  -> generic: prev / selected vs prev / head
    TreeView tree;
    NodePool* sandbox = nullptr;        // owned by App (freed there)
    DynamicArray<HoodStep> steps;
    int step = 0;
    bool playing = false;
    double stepStarted = 0.0;
    int speed = 1;                      // 0.5x / 1x / 2x
    std::string pendingKey, pendingValue;
    int memorySegment = 0;              // live / 1k / 10k / 100k
    std::string startPreview;           // screenshot option: preview this key once
    int startStep = -1;                 // ...and stop at this step
};
float drawHood(App& app, ImVec2 origin, float width);

// ---------------------------------------------------------------- 7.5 Integrity
struct IntegrityState {
    bool scanning = false;
    double scanStarted = 0.0;
    int checked = -1;                   // highest version shown as checked
    int forged = -1;                    // version found forged (-1 none)
    bool verified = false;
    std::string status = "Not verified yet";
    bool startVerify = false;           // screenshot option: run Verify once (after a forge if forgeFirst)
    bool forgeFirst = false;
};
float drawIntegrity(App& app, ImVec2 origin, float width);
/// Verify whole history with the scan animation, optionally after Forge v3 (the tour uses it).
void integrityVerify(App& app, bool forgeFirst);

// ---------------------------------------------------------------- 7.6 Guided Demo
struct DemoScene {
    std::string title, narration, presenter;
    DynamicArray<std::string> commands;
    std::string before, happens, result;
};
struct DemoState {
    bool loaded = false;
    DynamicArray<DemoScene> scenes;
    int current = 0;
    int ranUpTo = -1;                   // scenes already executed on the demo database
    bool playing = false;
    double sceneStarted = 0.0;
    int startScene = -1;                // screenshot option: open this scene first
};
float drawDemo(App& app, ImVec2 origin, float width);

/// Footer: team chips and course name. Returns its height.
float drawFooter(App& app, ImVec2 origin, float width);

}  // namespace gui
