# VS Code Setup & Roadmap — ChronoDB v2 (MacBook first)

## Part A — Libraries: none to download
ChronoDB uses **only the C++17 standard library**, which comes with the compiler: `<string>`, `<iostream>`, `<fstream>`, `<sstream>`, `<iomanip>`, `<chrono>`, `<ctime>`, `<thread>`, `<cassert>`, `<cstdint>`, `<cstddef>`, `<utility>`, `<random>`. Every data structure is written by the team. Colours are plain ANSI text, and the HTML export is plain text written to a file, so no libraries are needed for those either.
From the terminal you install **tools only**.

## Part B — MacBook setup (each Mac user, in this order)

**1. Apple developer tools.** This gives you the compiler `clang++`, `git`, the `lldb` debugger and the `leaks` checker.
```bash
xcode-select --install
```

**2. Homebrew**
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```
On Apple Silicon (M1–M4), also run the lines the installer prints, usually:
```bash
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
```
```bash
eval "$(/opt/homebrew/bin/brew shellenv)"
```

**3. Build tools + GitHub CLI**
```bash
brew install cmake ninja gh
```

**4. Graphviz (optional).** Only used to turn `EXPORT ... .dot` files into pictures; the `.html` export works without it.
```bash
brew install graphviz
```

**5. VS Code**
```bash
brew install --cask visual-studio-code
```
Open VS Code once, press Cmd+Shift+P, and run **"Shell Command: Install 'code' command in PATH"**.

**6. VS Code extensions**
```bash
code --install-extension ms-vscode.cpptools
```
```bash
code --install-extension ms-vscode.cmake-tools
```
```bash
code --install-extension anthropic.claude-code
```
Optional, only if debugging doesn't work:
```bash
code --install-extension vadimcn.vscode-lldb
```

**7. Git identity + GitHub login (own account per person; never share one)**
```bash
git config --global user.name "Your Full Name"
```
```bash
git config --global user.email "your-github-email"
```
```bash
gh auth login
```
Choose GitHub.com → HTTPS → Login with a web browser.

**8. Claude Code.** Click the Claude (spark) icon in the VS Code sidebar and sign in. You need a Claude Pro/Max plan or an Anthropic Console account.

**9. Check everything.** Each command must print a version:
```bash
clang++ --version && git --version && cmake --version && ninja --version && gh --version && gh auth status
```

## Part C — Windows teammate (if any)
1. Install the tools:
   - `winget install Microsoft.VisualStudioCode`
   - `winget install --id Git.Git -e`
   - `winget install --id GitHub.cli`
2. Install **MSYS2** from msys2.org (keep the folder `C:\msys64`). Open "MSYS2 UCRT64" and run `pacman -Syu` (run it again if the window closes). Then run:
   `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja`
3. Add `C:\msys64\ucrt64\bin` to your user PATH and restart VS Code.
4. Optional: Graphviz with `winget install graphviz`. For leak checks, use Dr. Memory (drmemory.org).
5. Same extensions and Git setup as on the Mac. Use **Windows Terminal** so the colours and ✔/✖ symbols show correctly (or `COLOR OFF`).

## Part D — Create the project (ONE member, e.g. Hamza)
1. Unzip the pack. Create the folder and copy the pack in (change the paths if your `dsa` folder is elsewhere):
```bash
mkdir -p ~/Documents/dsa/"final dsa project"
```
```bash
cp -R ~/Downloads/ChronoDB_AIDLC_Pack/. ~/Documents/dsa/"final dsa project"/
```
```bash
code ~/Documents/dsa/"final dsa project"
```
2. Click "Trust". Open `PROMPT_FOR_CLAUDE_CODE.md`, copy the text in the first box, and paste it into Claude Code.
3. Claude Code works in phases 0–5 and waits for your "continue" after each. Approve the commands it asks to run.
4. When CMake Tools asks for a kit, pick **Clang (arm64-apple-darwin)** (Mac) or **GCC ucrt64** (Windows).
5. On GitHub, add your teammates: repo → Settings → Collaborators → Add people.

**Already ran the old (v1) prompt?** Copy the new `docs/`, `report/`, `CLAUDE.md` and root `.md` files over the old ones (leave the `.git` folder alone). Then use the "Upgrading from v1" prompt at the bottom of `PROMPT_FOR_CLAUDE_CODE.md`.

## Part E — The other members
```bash
cd ~/Documents/dsa
```
```bash
gh repo clone mfarhanabid21987-cyber/DSA-FINAL-PROJECT-CHRONODB "final dsa project"
```
```bash
code "final dsa project"
```
Pick the kit, then press **Build** and **Run CTest** in the VS Code status bar. Claude Code reads `CLAUDE.md` by itself, so just say: "Hi, I'm Shivam, working on T-01."

## Part F — Daily loop (everyone)
1. `git checkout main && git pull`
2. `git checkout -b yourname/T-xx-short-name`
3. Claude Code: "I'm <name>, task T-xx. Teach me the concept first." Answer its check question.
4. Write the test first, then the code, **yourself**. Build and run CTest.
5. Claude Code: "Review my changes in src/X.cpp." Fix what it finds yourself.
6. `git add -A && git commit -m "T-xx: what you did"` (often), then `git push -u origin yourname/T-xx-short-name`
7. `gh pr create --fill` → a teammate reviews → merge → close the issue.

## Part G — 8-week roadmap
**Golden rule:** finish the core (M3) before any visual feature.
| Week | Milestone | Hamza | Shivam | Farhan | Done when |
|---|---|---|---|---|---|
| W1 | M0 Setup | Setup, review headers | Setup, DynamicArray (T-01) | Setup, Stack (T-02) | All 3 build; headers frozen; D-03 decided |
| W2 | M1 Foundations | NodePool (T-04), AVL insert + trace hooks (T-05) | FNV-1a + Merkle (T-03) | Stack done; study Diff | AC-01, AC-02, persistence (SET only) |
| W3 | M2 Versions | Tombstone DEL (T-06) | VersionTable + Clock (T-08), HashTable (T-09), Rollback (T-12) | Transactions start (T-11) | AC-04, AC-07, AC-11 |
| W4 | **M3 Core complete** | RANGE + KEYS (T-07) | ChangeLog, HISTORY, BLAME (T-13) | Diff (T-10), Transactions (T-11), facade + CLI (T-14) | Core AC all green: **gate** |
| W5 | M4 See it work | PointerSet (T-15), TREE (T-16), TRACE (T-17) | HASHVIZ (T-20) | STATS meter (T-21), coloured DIFF + LOG graph (T-22) | AC-15, 16, 19, 26 |
| W6 | M5 Power features | EXPORT (T-18), PLAY (T-19) | Time query (T-23), Tags (T-24), VERIFY (T-26) | UNDO/REDO (T-25), prompt + did-you-mean (T-27) | AC-17, 18, 20–25 |
| W7 | M6 Story & polish | Benchmark (T-29) | (stretch) Branches (T-32) | Story demo (T-28), everyone rehearses | AC-14, benchmark numbers |
| W8 | M7 Release | Leak check, report, mock viva | same | same | Release checklist done, tag `v1.0` |

## Part H — Build / run / test cheat-sheet (Mac)
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```
```bash
cmake --build build
```
```bash
ctest --test-dir build --output-on-failure
```
```bash
./build/chronodb
```
Inside ChronoDB, type `HELP`, then `DEMO` for the story (or `RUN demo/story.txt`).
Benchmark (Release build, no TAMPER):
```bash
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF && cmake --build build-release && ./build-release/chronodb_bench
```
Leak check:
```bash
leaks --atExit -- ./build/chronodb_tests
```
Memory-error check (sanitizers):
```bash
cmake -S . -B build-asan -G Ninja -DCHRONODB_ASAN=ON && cmake --build build-asan && ./build-asan/chronodb_tests
```
Open the exported picture:
```bash
open exports/sharing.html
```

## Part I — Common problems
| Symptom | Fix |
|---|---|
| `xcrun: error: invalid active developer path` | Run `xcode-select --install` again (often needed after a macOS update) |
| `brew: command not found` | Run the two `eval`/`echo` lines from step 2, then open a new terminal |
| `code: command not found` | Step 5: "Shell Command: Install 'code' command in PATH" |
| CMake Tools asks for a kit / none found | Cmd+Shift+P → "CMake: Scan for Kits" → choose Clang |
| Colours show as `[32m` garbage | Use the VS Code terminal or macOS Terminal; on Windows use Windows Terminal; or `COLOR OFF` |
| `DEMO` can't find `demo/story.txt` | Start `chronodb` from the project folder (the launch.json sets this for debugging) |
| `TAMPER` says not available | You're running the Release build; use the Debug build for the demo |
| Claude Code writes a whole core structure | Say "Follow CLAUDE.md, mentor only" and reject the edit |
| Push rejected | `git pull --rebase origin main`, fix conflicts, push again |
