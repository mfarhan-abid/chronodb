# VS Code Setup & Roadmap — ChronoDB (do this in order)

> **Visual Studio Code vs Visual Studio 2022.** This guide uses **VS Code**, because Claude Code has an official VS Code extension. If you meant Visual Studio 2022: install the "Desktop development with C++" workload (it includes MSVC, CMake and Ninja), use *File → Open → Folder* on the project (VS reads `CMakeLists.txt` by itself), and run Claude Code from its terminal (*View → Terminal*, then type `claude`). Everything else below stays the same.

## Part A — What you need (each of the 3 members installs this)

### Libraries
**No third-party libraries.** ChronoDB uses only the C++17 standard library, and only for:
`<string>`, `<iostream>`, `<fstream>`, `<sstream>`, `<iomanip>`, `<chrono>`, `<ctime>`, `<cassert>`, `<cstdint>`, `<cstddef>`, `<utility>`, `<random>` (tests/benchmark only).
Every data structure (dynamic array, stack, persistent AVL, hash table, version table, transaction manager, diff, change log) is written by the team. Nothing to download with a package manager.

### Tools
| Tool | Why | Windows | macOS |
|---|---|---|---|
| VS Code | Editor | `winget install Microsoft.VisualStudioCode` | code.visualstudio.com |
| Git | Version control | `winget install --id Git.Git -e` | `xcode-select --install` (included) |
| GitHub CLI `gh` | Create repo, PRs, issues from the terminal | `winget install --id GitHub.cli` | `brew install gh` |
| C++ compiler (C++17) | Build | MSYS2 → g++ (UCRT64), see A1 | Apple clang from `xcode-select --install` |
| CMake ≥ 3.16 | Build system | MSYS2 package (A1) | `brew install cmake` |
| Ninja | Fast build backend | MSYS2 package (A1) | `brew install ninja` |
| Debugger | Step through code | gdb (MSYS2 package) | lldb (included with Xcode tools) |
| Leak checker | "No memory leaks" grade | Dr. Memory (drmemory.org) or WSL + Valgrind | `leaks` (built in) |
| Claude account | Claude Code | Claude Pro/Max plan or an Anthropic Console (API) account | same |

macOS needs Homebrew first: see brew.sh.

### A1. Windows compiler (MSYS2) — exact steps
1. Download and run the installer from **msys2.org**; keep the default folder `C:\msys64`.
2. Open the **"MSYS2 UCRT64"** app from the Start menu and run:
   ```
   pacman -Syu
   ```
   If it closes the window, open "MSYS2 UCRT64" again and run `pacman -Syu` once more.
3. Install the toolchain:
   ```
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```
4. Add `C:\msys64\ucrt64\bin` to your PATH: Start → "Edit environment variables for your account" → `Path` → New → paste → OK. **Restart VS Code** (and any terminals).
5. Check in a new PowerShell window — every command must print a version:
   ```
   g++ --version
   cmake --version
   ninja --version
   gdb --version
   git --version
   gh --version
   ```

### A2. Git identity (each member, on their own laptop — never share a login)
```
git config --global user.name "Your Full Name"
git config --global user.email "the-email-on-your-github-account"
gh auth login
```
For `gh auth login` choose GitHub.com → HTTPS → "Login with a web browser".

### A3. VS Code extensions
Open VS Code → Extensions (Ctrl+Shift+X / Cmd+Shift+X) → install:
| Extension | Publisher | Purpose |
|---|---|---|
| **C/C++** | Microsoft | IntelliSense, debugging |
| **CMake Tools** | Microsoft | Configure / build / test / run buttons |
| **Claude Code** | Anthropic | The AI mentor |
| GitHub Pull Requests | GitHub | Review PRs inside VS Code (optional) |
| GitLens | GitKraken | See who wrote each line (optional, nice for BLAME-style review) |
| CodeLLDB | Vadim Chugunov | Only if debugging fails on a Mac (optional) |

After installing **Claude Code**, click its icon (spark) in the sidebar and sign in with your Claude account.

## Part B — One-time project creation (ONE member does this, e.g. Hamza)

1. Inside your existing **`dsa`** folder, create a folder named exactly **`final dsa project`**.
   (Spaces in the name are fine; the build files are tested with spaces. Always put the path in quotes in the terminal.)
2. Copy **everything from this pack** into `final dsa project`, so it looks like:
   ```
   dsa/
   └─ final dsa project/
      ├─ CLAUDE.md
      ├─ PROMPT_FOR_CLAUDE_CODE.md
      ├─ VS_CODE_SETUP_AND_ROADMAP.md
      ├─ START_HERE.md
      ├─ report/REPORT_OUTLINE.md
      └─ docs/ 00_Overview.md … 07_Glossary.md, PROPOSAL.md, MENTOR_BRIEF.md
   ```
   (You can also drop the original `DSA_PROJECT_PROPOSAL.pages` in `docs/`, but Claude Code **cannot read .pages files** — that is why `docs/PROPOSAL.md` contains its text. If you want the original too, export it from Pages as PDF: File → Export To → PDF.)
3. VS Code → **File → Open Folder… → `final dsa project`** (open this folder itself, not `dsa`), and click "Trust".
4. Open the Claude Code panel. Open `PROMPT_FOR_CLAUDE_CODE.md`, copy the prompt inside the box, paste it into Claude Code, send.
5. Claude Code works in phases and **stops after each phase** for your "continue". Approve the commands it asks to run (git, gh, cmake). At the end you will have:
   - a private GitHub repo (ours: `DSA-FINAL-PROJECT-CHRONODB`) with all docs and the scaffold pushed,
   - a build that compiles and a test run that passes (stubs),
   - one GitHub Issue per task T-00…T-17.
6. On GitHub: repo → **Settings → Collaborators → Add people** → add Shivam and Farhan (they must accept the email invite).

## Part C — The other two members
```
cd "path/to/dsa"
gh repo clone mfarhanabid21987-cyber/DSA-FINAL-PROJECT-CHRONODB "final dsa project"
```
Then *File → Open Folder → `final dsa project`* in VS Code, let CMake Tools configure (pick the GCC/Clang kit when asked), and press **Build**, then **Run CTest** in the status bar. Claude Code picks up `CLAUDE.md` automatically — just say "Hi, I'm Shivam, working on T-01".

## Part D — Daily loop (everyone)
1. `git checkout main && git pull`
2. `git checkout -b yourname/T-xx-short-name`
3. Claude Code: "I'm <name>, task T-xx. Teach me the concept first." Answer its check question.
4. Write the test, then the code — **yourself**. Build (F7 or CMake: Build) and run CTest.
5. Claude Code: "Review my changes in src/X.cpp." Fix issues yourself.
6. `git add -A && git commit -m "T-xx: what you did"` (often!), `git push -u origin yourname/T-xx-short-name`
7. `gh pr create --fill` → a teammate reviews → merge → update the task table / close the issue.

## Part E — Roadmap (6 weeks; compress if your deadline is sooner)
| Week | Goal | Who | Done when |
|---|---|---|---|
| W1 | Setup + scaffold + agree interfaces | All | All 3 build & run CTest; headers frozen; memory decision D-03 recorded in TRD |
| W2 | DynamicArray, Stack, NodePool, persistent AVL insert/get | Shivam, Farhan, Hamza | AC-01, AC-02 + persistence test (SET only) pass |
| W3 | VersionTable, HashTable, tombstone DEL, ROLLBACK | Shivam, Hamza | AC-04, AC-07, AC-11 pass |
| W4 | RANGE, DIFF, Transactions | Hamza, Farhan | AC-05, AC-06, AC-08 pass |
| W5 | HISTORY, BLAME, full CLI, demo script, benchmark | Shivam, Farhan | AC-09, AC-10, AC-13, AC-14 pass |
| W6 | Leak check, report, mock viva, tag v1.0 (stretch: real delete) | All | Release checklist in `docs/06_Deployment.md` complete |

## Part F — Build / run / test cheat-sheet
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```
```
cmake --build build
```
```
ctest --test-dir build --output-on-failure
```
Run the program — Windows: `.\build\chronodb.exe` · macOS/Linux: `./build/chronodb`, then type `HELP` or `RUN demo/student_marks.txt`.

## Part G — Common problems
| Symptom | Fix |
|---|---|
| `g++` / `cmake` "not recognized" | PATH step A1.4 not done, or VS Code not restarted |
| CMake Tools asks for a kit | Choose "GCC … ucrt64" (Windows) or "Clang" (Mac); Command Palette → "CMake: Scan for Kits" |
| `chronodb.exe` missing DLL when double-clicked | The CMakeLists links statically for MinGW; rebuild after a clean (`delete build folder`) |
| `gh: command not found` after install | Restart the terminal/VS Code |
| Claude Code writes a whole AVL/hash table | Say: "Follow CLAUDE.md — mentor only." and reject the edit |
| Push rejected | `git pull --rebase origin main`, fix conflicts, push again |
