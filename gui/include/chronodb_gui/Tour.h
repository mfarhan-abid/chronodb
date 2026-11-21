#pragma once
// Tour — the "Watch the demo" guided tour (added after GUI-08 at the team's request).
// About 48 seconds, big screen: the window is maximised, the page is driven step by step (data added, changes grouped,
// time scrubbed, a time jump, the insert animation, a forged version caught, undo), a spotlight rings the exact control
// being used and a large caption explains it. It runs on its OWN empty ChronoDB, so the user's data is untouched and
// comes back when the tour ends. Every action goes through the same facade calls the buttons use.

#include <string>

#include "imgui.h"

class ChronoDB;

namespace gui {

class App;

class Tour {
public:
    /// Starts the tour from step 0 (swaps in a fresh database, asks for a maximised window).
    void start(App& app);
    /// Screenshot helper: starts and applies steps 0..step-1 at once, then shows `step`.
    void startAt(App& app, int step);
    /// Ends the tour: the user's database, selection and window size come back.
    void stop(App& app);
    bool active() const { return running; }

    /// Before the page is drawn: runs the current step's action once, scrolls, advances on time.
    void update(App& app);
    /// After the page: dims everything except the spotlighted control and draws the caption panel.
    void draw(App& app, float width, float height);

    /// Number of steps and their total length in seconds.
    static int stepCount();
    static float totalSeconds();

private:
    void runAction(App& app, int index);

    bool running = false;
    bool paused = false;
    bool actionDone = false;
    int step = 0;
    double stepStart = 0.0;
    double pausedFor = 0.0;
    ChronoDB* tourDb = nullptr;
    std::string savedKey;                // the user's selected key, given back by stop()
};

}  // namespace gui
