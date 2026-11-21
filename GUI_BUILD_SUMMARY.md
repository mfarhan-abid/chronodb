# GUI build summary (branch `gui-build`, 2026-11-21)

All phases of `ChronoDB_Final_GUI_Pack/PROMPT_FOR_CLAUDE_CODE.md` (0–8) were run in one go, as asked: no stops between phases, the planned driver named at the top of each commit message, one commit per phase, **nothing pushed and no remote changed**.

**Final state:**
- Clean rebuild with **0 warnings**.
- `ctest`: **181 passed, 0 failed**.
- The console story runs with only its 2 planned errors.
- `leaks --atExit` on `chronodb_tests`: **0 leaks**.
- The console-only build (`-DCHRONODB_GUI=OFF`) works.
- `chronodb_gui` runs and was checked against every design screen, using its screenshot mode.

| Commit | Phase |
|---|---|
| `c12961f` | GUI-00 design pack copied into `gui/` |
| `eea0aa6` | GUI-01 backup tag + console cleanup + docs |
| `c0fce25` | GUI-02 foundation |
| `95bfc36` | GUI-03 Overview |
| `d9db7ae` | GUI-04 Time Travel |
| `666fbba` | GUI-05 Under the Hood |
| `f90d273` | GUI-06 Integrity |
| `255337b` | GUI-07 Guided Demo |
| `e7a0999` | GUI-08 polish, tests, screenshots, docs |

(A final commit adds this summary.)

---

## What was built, per phase

**Phase 0: understand (no code).** I read the pack and checked the tools: clang 21, CMake 4.5, Ninja 1.13, git clean, and GitHub reachable for the downloads.

**GUI-01 (driver: Farhan).**
- **Backup tag:** annotated tag `v1.0-console` on `3f790b7`, the last console-only commit. Local only.
- **Removed:** BRANCH / CHECKOUT / BRANCHES (commands, HELP, `ChronoDB::branch/checkout`, `tests/test_branches.cpp`) and `LOG --graph`.
- **Singular counts:** "1 change", "1 staged change", "1 key", "1 shared subtree", "1 version".
- **Docs:**
  - PRD: FR-29/AC-27 removed, FR-12 updated, new §18 GUI.
  - TRD: D-18 removed, STATS complexity note, new §13 GUI layer.
  - Plan: T-32 removed, GUI-01..08 table.
  - Testing: branches row removed, GUI manual checklist.
  - README and report wording.

**GUI-02 (driver: Farhan).**
- **CMake:** option `CHRONODB_GUI` (ON). GLFW 3.4 and Dear ImGui v1.91.5 come via FetchContent. Library warnings are switched off; ours stay on.
- **`main_gui.cpp`:**
  - 1440×900 window (minimum 1280×800), OpenGL 3.2 core, Retina fonts, vsync.
  - A screenshot mode: `--screenshot`, `--section`, `--scroll`, `--size`, `--empty`, `--hood-preview/--hood-step`, `--verify/--forge-verify`, `--scene`.
- **Building blocks:** fonts (Inter + Oswald, Lucide merged), theme tokens, glass panels, motion (scroll reveal, count-up, tweens), the widget set, and `TreeView`.
- **`App`:** the one scrolling page with smooth navigation and the sticky glass top bar (live count-up stats, search with did-you-mean, undo/redo, author popover), plus toasts for every `Status`.

**GUI-03 (drivers: Hamza = hero tree, Farhan = left card + toolbar + bottom row, Shivam = version list).**
- **Selected-key card:** value, changed-in versions, depth bar, blame, bucket/versions tiles, History/Blame.
- **Toolbar:**
  - add-key popover with roll field, subject chips and mark stepper
  - sample class
  - 1,000 random marks
  - edit/delete popover
  - Group changes = BEGIN, with staged counter, Commit and Cancel
  - full-width toggle
- **Hero:** gradient CHRONODB wordmark, floating tree (new nodes filled), and a draggable version scrubber that selects the version for the whole page.
- **Version list:** Restore, filter, and an "All N versions" popover.
- **Bottom row:** tree view, memory saved, undo, hash-table bars, integrity.

**GUI-04 (driver: Shivam).**
- **Viewing grid:** `db.range` at the selected version.
- **Jump to a time:**
  - The result comes from `db.resolve("@\"time\"")`.
  - The dot strip replays the same binary search to show the probed versions; "found in N steps".
- **What changed:** `db.diff`, with version pickers.
- **Key timeline:** Full history, Blame and Restore.

**GUI-05 (driver: Hamza).**
- **Tree card:** new vs shared (via `PointerSet`), with nodes keyed by key so they glide 0.55 s between trees.
- **Try an insert:**
  - Runs on a **sandbox** `NodePool` with a recording `TraceSink`; the database is never touched.
  - The preset keys are found live, by dry runs, so they always show one single rotation, one double rotation and one with no rotation.
- **Step player:** one step per trace event, current-node ring, imbalance ring, and the rotation switches to the new tree. Prev/play/next and 0.5×/1×/2×.
- **Apply for real:** calls `db.set`.
- **Memory card:** live / 1k / 10k / 100k.

**GUI-06 (driver: Shivam).**
- **Seal-chain grid:** scan animation every 0.17 s; checked blocks turn white, a forged block turns black and the scan stops.
- **Formula insets:** node hash, version seal, checked once.
- **Verify card:** Verify whole history = `db.verify("all")`. **Forge v3** appears only with `CHRONODB_DEMO_TOOLS`.

**GUI-07 (driver: Farhan, scene text by all).**
- **Scenes:** parses `demo/story.txt` into 8 scenes. Each scene's commands really run on the separate demo `ChronoDB`; going back rebuilds that database.
- **Stage:** "before → what happens → result" from the real heads and key counts.
- **Controls:** presenter per scene, player, story list and Exit demo.

**GUI-08 (drivers: all).**
- **Keyboard:** Cmd/Ctrl+Z, Cmd/Ctrl+Shift+Z, Cmd/Ctrl+F, keys 1–5.
- **Empty states and narrow layout:** both checked, and the grids stack below 1180 px.
- **Fix:** the step player went back to the old tree after a rotation.
- **Screenshots:** 6 real ones in `report/screens/`.
- **Docs:**
  - GUI checklist filled in `docs/05_Testing.md`
  - README GUI section
  - deployment notes
  - report "User interface" paragraph and an updated, honest "Use of AI" note

## Files created
- `gui/include/chronodb_gui/`: `App.h`, `Theme.h`, `Fonts.h`, `Glass.h`, `Widgets.h`, `Motion.h`, `TreeView.h`, `Sections.h`.
- `gui/src/`: `main_gui.cpp`, `App.cpp`, `Theme.cpp`, `Fonts.cpp`, `Glass.cpp`, `Widgets.cpp`, `Motion.cpp`, `TreeView.cpp`, `OverviewSection.cpp`, `TimeTravelSection.cpp`, `HoodSection.cpp`, `IntegritySection.cpp`, `DemoSection.cpp`.
- `gui/assets/` and `gui/design/`, copied from the pack.
- `report/screens/01_overview.png` … `06_empty_start.png`.
- This file.

The GUI's own lists use our `DynamicArray`. No `std::vector`, `map` or other std containers are used anywhere in `gui/`.

## Accessor added to ChronoDB
- **`bool canUndo() const` and `bool canRedo() const`:** read-only and O(1), with doc comments.
  - **Why:** the GUI needs them for the disabled look of the undo/redo buttons.
  - **Test:** `can_undo_can_redo_accessors` in `tests/test_undo_redo.cpp`.
  - Nothing else in the core changed; the GUI-01 removals were requested by the prompt.

## Where the GUI does not match the design
- **Data on screen:**
  - **Startup data:** the app starts with the story's data minus TAMPER, so the top bar shows 15 / 9 / **47 / 1.9×**. The design shows 49 / 1.8×, which is the state *after* Forge v3; forging in the app gives exactly those numbers.
  - **Version list:** shows the latest versions (v14…v10, including the story's undo/redo versions). The design shows v11…v8.
  - **Memory card:** the 1k/10k/100k figures are **our measured benchmark** (9,356 / 368,674; 127,919 / 36,962,978; 1,610,239 / 3,685,137,268). The spec lists slightly different numbers from another run.
- **Behaviour I chose:**
  - **Preset keys:** "Try an insert" presets are chosen live (on today's tree, for example 25k-0904 RR, 25k-0001 none, 25k-0806 RL), not fixed to 25k-0350 / 0999 / 0700.
  - **Key timeline Restore:** restores the version *just before the key's last change*. The design's label "Restore v10" did not define the rule.
  - **Demo text:** narration is the first `#SAY` of each scene from `demo/story.txt`, not the designer's sample sentences. The before / what-happens / result strip is generated from what actually ran.
  - **Full-screen button:** gives the hero the full width (the side cards hide). It is not OS full screen.
  - **Version-list filter:** a round button that cycles all → by author → tagged, not a dropdown.
- **Layout and look:**
  - **Speed control:** the 0.5×/1×/2× control sits in the tree card's title row. The design has no place for it.
  - **Seal chain:** the grid shows a window of 12 versions, keeping a forged block visible. Older blocks scroll out of that window.
  - **Sizes:** some type sizes differ slightly (wordmark 124 instead of 118, section titles 56 instead of 54). Background blobs use 48 rings instead of 24 to avoid banding on Retina.
  - **Top bar:** its glass is a little denser than in the prototype, so scrolled text stays readable under it.
  - **Stacking:** the minimum window is 1280, so the below-1180 stacking only shows when the window is forced smaller (for example `--size 1100x800`).
- **GUI leak check:** `leaks --atExit` on `chronodb_gui` reports 427 small leaks (about 27 KB). Every one of them is inside macOS frameworks (AppKit, CoreText, the OpenGL/Metal driver); none comes from our code or ImGui.

## Left to do
1. **Review by the drivers:** each named driver should read their phase's files and be able to explain them in the viva. All commits were made from this laptop's identity (M. Farhan Abid) with `Co-Authored-By: Claude`. Ownership step 1 of `ROADMAP.md` (each member re-implements their core module) was not part of this run.
2. **Accidental pack copy:** the `GUI-01` commit picked up the unzipped `ChronoDB_Final_GUI_Pack/` folder (about 9 MB of duplicate files). GUI-08 untracked it and added it to `.gitignore`, but the copy is still in that commit. **Squash-merge** `gui-build` (or rebase it) so it does not reach GitHub.
3. **Push when ready:**
   - `git push origin v1.0-console`
   - `git push -u origin gui-build`
   - then open a PR.
   - On GitHub, close issue #51 (T-32 branches) as "removed from scope".
4. **Click-through:** the checklist items marked "click-through needed" in `docs/05_Testing.md` §7 (buttons, popovers, keyboard, smooth scrolling). Screenshots cannot press buttons.
5. **Report:**
   - cut `report/REPORT.md` to 2–4 pages (ROADMAP step 5)
   - fill §12 (who did what)
   - agree on the AI-use note
6. **Missing guide:** `docs/09_Code_Guide.md` does not exist. The prompt only used it "if present", so it was not created.
7. **Windows:** untested. The CMake code has the MSVC/MinGW branches, but only macOS was built and run.

---

## Update: "Watch the demo" tour and calmer motion (branch `gui-tour`, merged into `gui-build`)
Changes requested by the team after GUI-08.
- **New top-bar button "Watch the demo · 49 s"** (white pill). It replaces the "Time-travel store" pill, which only scrolled to the top, just like the grid button.
- **Clicking it:**
  - maximises the window
  - swaps in a fresh, empty database, so the user's data is untouched
  - plays a 15-step guided tour of about 49 seconds
- **What the tour shows:**
  - welcome
  - add a mark
  - load the class
  - the version list
  - group changes, then commit
  - the late-night edit
  - scrubbing back
  - the 18:00 time jump
  - what changed
  - blame
  - the path-copying animation
  - forging v3 and verifying
  - undo
  - "your turn"
- **How it looks:** each step performs the real action through the same facade calls the buttons use, scrolls to the right section, dims the page except the exact control (ringed), and explains it in a large caption.
- **Controls:** pause/play, next, exit. The keyboard also works: Space pauses, Esc exits.
- **When it ends:** the user's database, selected key and window size come back.
- **Calmer motion, about 30% less:**
  - mouse-wheel/trackpad scroll ×0.7
  - nav smooth-scroll 12% → 8.4% per frame
  - hover lift 2 → 1.4 px, version-card slide 4 → 2.8 px
  - card reveal 0.7 → 1.0 s, stagger 0.08 → 0.11 s
  - count-up 1.1 → 1.5 s
  - tree glide 0.55 → 0.78 s
  - scrubber knob 0.35 → 0.5 s

  These deliberately differ from DESIGN_SPEC §6.
- **Code:**
  - New: `gui/include/chronodb_gui/Tour.h` and `gui/src/Tour.cpp`.
  - `App::db` is now a pointer, so the tour can swap databases; the user's database is `App::userDb`.
  - A spotlight registry (`App::mark` / `findMark`).
  - Public helpers `timeJump()` and `integrityVerify()`, so the tour uses the same code as the cards.
  - Screenshot option `--tour-step N`.
- **Checks:** 0 warnings, ctest 181 passed, and a full real-time tour run traced from start to stop.
