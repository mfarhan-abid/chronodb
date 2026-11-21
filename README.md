# ChronoDB

**A time-travel key-value store that shows its own data structures.**

ChronoDB is a command-line key-value store in C++17 that never overwrites anything: every change creates a new immutable version, and every earlier version stays readable by number, tag or clock time. Versions share unchanged data through a persistent AVL tree built with path copying, so a new version costs about log n new nodes instead of a full copy. ChronoDB also makes that idea visible: it draws the tree with new and shared nodes coloured, traces every rotation, exports a picture of two versions sharing memory, and proves that history was not tampered with. All core data structures are written by the team from scratch.

Data Structures final project — FAST-NUCES Karachi, Section B. Demo story: *"Who changed the mark?"*

## Features
**Core:** `SET` / `GET` / `DEL` with tombstones · `GET key @ref` for any past version · `RANGE` · `DIFF` with statistics · `ROLLBACK` · `BEGIN` / `COMMIT` / `ABORT` · `HISTORY` · `BLAME` · `LOG` · hash-table fast path for the latest value.

**See it work:** `TREE` and `TREE --compare` (new vs shared nodes) · `TRACE` (every comparison, copy and rotation) · `EXPORT` to `.dot` / offline `.html` · `PLAY` time-lapse · `HASHVIZ` · `STATS` memory meter (path copying vs copy-everything).

**Desktop GUI:** `chronodb_gui`, a one-page frosted-glass interface over the same database (see below).

**Power features:** time queries `@"2026-11-20 18:00"` and `CLOCK` · tags (`TAG`, `@name`) · `UNDO` / `REDO` · `KEYS prefix*` · did-you-mean for typos · Merkle seals with `VERIFY` (and `TAMPER` in demo builds) · smart prompt and colours; the guided story lives in the GUI (Guided Demo / Watch the demo).

## Team
| Roll no. | Name |
|---|---|
| 25k-0801 | Hamza Safdar |
| 25k-0580 | Shivam Kumar |
| 25k-0799 | M. Farhan Abid |

## Build, run, test, demo
Requirements: a C++17 compiler (Apple clang / g++ / MSVC), CMake ≥ 3.16, Ninja. No third-party libraries. Graphviz is optional (only for viewing `.dot` exports).

macOS / Linux:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/chronodb
```
Windows (MSYS2 UCRT64 g++ + Ninja): the same commands, then `.\build\chronodb.exe`.

### Console (menu)
`./build/chronodb` starts a friendly numbered menu that mirrors the GUI; `./build/chronodb --plain` turns off colours, and `./build/chronodb --commands` starts the original command line (for experts and the viva; `RUN demo/story.txt` works there).
```
 1 View all data            2 Add or change a value    3 Delete a key
 4 Search                   5 Time travel              6 Compare two versions
 7 History of a key         8 Undo, redo or restore    9 Group changes
10 Under the hood          11 Check history is safe   12 Admin tools
 H Help                     0 Exit
```
Add your first mark:
1. Start `./build/chronodb`, answer **y** to load the sample class and press Enter to keep the name `clerk_ali`.
2. Type **2** (Add or change a value), then **1** (Student mark).
3. Type a new roll number, e.g. **25k-0123**.
4. Type **1** for the subject DS.
5. Type the mark, e.g. **76**, and answer **y**.
6. You see `Saved as v9. Only the path to this key was copied (4 nodes); everything else (5) is shared with v8.` Type **?** at any question for help.

### Desktop GUI
The first build downloads Dear ImGui and GLFW automatically (internet needed once).
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/chronodb_gui
```
Run it from the project folder (it loads fonts from `gui/assets/` and the story from `demo/`). It starts with the story's sample data; `./build/chronodb_gui --empty` starts with an empty database.

**Start with the white “Watch the demo · 49 s” button in the top bar:** it maximises the window and plays a guided tour of every main feature on its own empty database (your data comes back afterwards; Space pauses, Esc exits).

One scrolling page with a sticky glass top bar: **Overview** (selected key, toolbar, CHRONODB wordmark with the floating tree and a version scrubber, version list with Restore), **Time Travel**, **Under the Hood** (step-by-step insert on a sandbox), **Integrity** (verify / forge) and **Guided Demo**. Keyboard: Cmd+Z undo, Cmd+Shift+Z redo, Cmd+F search, 1–5 jump to a section. Screenshots: [report/screens/](report/screens/). Screenshot mode (used for the report): `./build/chronodb_gui --screenshot out.bmp --section 2` (see the top of `gui/src/main_gui.cpp`). Console only, without the GUI: `cmake -S . -B build-console -G Ninja -DCHRONODB_GUI=OFF && cmake --build build-console`.

Story script (console, expert mode): start `chronodb --commands` **from the project folder**, then type `RUN demo/story.txt`. Use the Debug build: `TAMPER` only exists when `CHRONODB_DEMO_TOOLS=ON`.

Release build for the benchmark (no TAMPER backdoor):
```
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF
cmake --build build-release
./build-release/chronodb_bench
```
Exports go to `exports/` (open `exports/sharing.html` in a browser). Leak check on macOS: `leaks --atExit -- ./build/chronodb_tests`.

## Member-to-module table
(Proposed in [docs/03_Implementation_Plan.md](docs/03_Implementation_Plan.md) §2 — confirm in a team meeting.)

| Member | Core | Insight / power features |
|---|---|---|
| **Hamza Safdar** (25k-0801) | NodePool, Persistent AVL (insert, rotations, tombstones, range, prefix) | PointerSet, TREE / --compare, TRACE, EXPORT, PLAY, benchmark |
| **Shivam Kumar** (25k-0580) | DynamicArray, Merkle/FNV-1a, VersionTable + Clock, HashTable, Rollback consistency, ChangeLog | HASHVIZ, time query, tags, VERIFY/TAMPER, (stretch) branches |
| **M. Farhan Abid** (25k-0799) | Stack, Diff, Transactions, ChronoDB facade + CLI | STATS meter, coloured DIFF + LOG --graph, UNDO/REDO, smart prompt + did-you-mean, story demo |

## Documents
- [CLAUDE.md](CLAUDE.md) — mentor rules for Claude Code
- [docs/00_Overview.md](docs/00_Overview.md) — lifecycle map, what v2 is, gates
- [docs/PROPOSAL.md](docs/PROPOSAL.md) — approved course proposal
- [docs/MENTOR_BRIEF.md](docs/MENTOR_BRIEF.md) — mentor brief and v2 teaching addendum
- [docs/01_PRD.md](docs/01_PRD.md) — requirements FR-01..29, AC-01..27
- [docs/02_TRD.md](docs/02_TRD.md) — three-layer design, interfaces, complexities, decisions D-01..D-18
- [docs/03_Implementation_Plan.md](docs/03_Implementation_Plan.md) — tasks T-00..T-32, milestones M0..M7
- [docs/04_Implementation.md](docs/04_Implementation.md) — coding rules and workflow
- [docs/05_Testing.md](docs/05_Testing.md) — test plan and golden tests
- [docs/06_Deployment.md](docs/06_Deployment.md) — build, release, leak check, submission
- [docs/07_Glossary.md](docs/07_Glossary.md) — terms
- [docs/08_Demo_Story.md](docs/08_Demo_Story.md) — the story demo and viva questions
- [report/REPORT.md](report/REPORT.md) — final report draft (benchmark, complexity audit, testing)
- [report/REPORT_OUTLINE.md](report/REPORT_OUTLINE.md) — final report outline
- [report/leak_check.txt](report/leak_check.txt) — leak-check evidence (AC-12)
- [VS_CODE_SETUP_AND_ROADMAP.md](VS_CODE_SETUP_AND_ROADMAP.md) — setup and 8-week roadmap
