# Prompt to paste into Claude Code (VS Code)

Open the folder `dsa/final dsa project` in VS Code (it must already contain this pack), open the Claude Code panel, and paste everything inside the box below as your first message.

> Already ran the old (v1) prompt? Don't paste this one. Use the **"Upgrading from v1"** prompt at the bottom instead.

---

```text
You are working in the folder "final dsa project" (inside my "dsa" folder). It contains our AI-DLC document pack for ChronoDB v2, our Data Structures final project (C++17, team of 3): a time-travel key-value store that visualises its own data structures (TREE, TRACE, EXPORT, PLAY, HASHVIZ, STATS) and has tamper-evident history (Merkle seals, VERIFY), presented as the story demo "Who changed the mark?".

READ FIRST, in this order: CLAUDE.md, docs/00_Overview.md, docs/PROPOSAL.md, docs/MENTOR_BRIEF.md (including the v2 addendum), docs/01_PRD.md, docs/02_TRD.md, docs/03_Implementation_Plan.md, docs/04_Implementation.md, docs/05_Testing.md, docs/06_Deployment.md, docs/07_Glossary.md, docs/08_Demo_Story.md.
These documents are the source of truth. CLAUDE.md defines your role: you are our MENTOR, not the author. You may generate only the NON-core scaffolding listed in CLAUDE.md §2. Every core structure and algorithm listed there stays a TODO stub that we write ourselves.

Work in the phases below. At the end of EACH phase, show me a short summary and STOP until I reply "continue". Ask before any command that changes GitHub.

PHASE 0 — Understand and check tools
1. In at most 15 lines, summarise ChronoDB v2: the three layers, the modules and owners, the M3 "core complete" gate, and your mentor rules, so I can confirm you understood.
2. Detect my OS. Run and report: git --version, clang++ --version (macOS) or g++ --version, cmake --version, ninja --version, gh --version, gh auth status, git config user.name, git config user.email. Also report whether `dot -V` (Graphviz) exists; it is optional.
3. If anything required is missing, tell me exactly how to install it using VS_CODE_SETUP_AND_ROADMAP.md, and wait.

PHASE 1 — Local git repository
1. git init with branch "main" in THIS folder (do not create a nested folder).
2. .gitignore: build/, build-*/, out/, exports/*, !exports/.gitkeep, *.exe, *.o, *.obj, *.pdb, .DS_Store, Thumbs.db, .cache/, compile_commands.json, .vscode/*.log. Create exports/.gitkeep.
3. README.md: title and tagline ("a time-travel key-value store that shows its own data structures"), a short feature list grouped as Core / See it work / Power features, team, build/run/test/demo commands from docs/06_Deployment.md, the member-to-module table from docs/03_Implementation_Plan.md §2, and links to docs/.
4. Commit: "T-00: add AI-DLC documents v2 (PRD, TRD, plan, testing, deployment, demo story)".

PHASE 2 — GitHub repository
1. Ask me to confirm, then run: gh repo create chronodb --private --source . --remote origin --push
   (If the name is taken, propose "chronodb-dsa" and ask.)
2. Show me the repo URL. Remind me to add my two teammates under Settings → Collaborators.

PHASE 3 — Scaffold (non-core only), exactly as TRD §4
1. CMakeLists.txt: copy EXACTLY the one in docs/06_Deployment.md §2.
2. include/chronodb/*.h: one header per TRD §5 component, with the draft signatures from TRD §5 (a draft contract we will review; do not invent extra public functions). Each function gets a one-line doc comment with its purpose and its target complexity from TRD §6. Use #pragma once.
3. src/*.cpp and the templates (DynamicArray.h, Stack.h): stub bodies only, in the form
      // TODO(<owner>, T-xx): <what to implement, 1-3 lines, citing the TRD section>
   plus the simplest placeholder return so it compiles. Owners and task IDs come from docs/03_Implementation_Plan.md §2 and §4. NO real algorithm code for anything CLAUDE.md lists as core.
4. You MAY fully write these non-core parts:
   a) include/chronodb/Ansi.h (colour helper, on/off; plain ASCII symbols OK/ERR/-> when off).
   b) src/main.cpp: ASCII-art "ChronoDB" banner (shows head version and key count), REPL loop with the smart prompt from CommandParser::prompt().
   c) src/CommandParser.cpp: tokenizer (double quotes, case-insensitive command names), argument-count checks, version-reference strings (vN, @vN, @tag, @"YYYY-MM-DD HH:MM", @head) passed through to the facade, HELP and HELP <command> text for every command in PRD §7, COLOR ON|OFF, TRACE ON|OFF wiring, RUN, DEMO, EXIT, printing of results. Unknown commands call suggest::closest (a stub for now). Facade methods are stubs returning Status{false, "not implemented yet (T-xx)"}.
   d) src/Demo.cpp: the story runner (#SCENE, #SAY, #PAUSE, echo + run other lines; pauses optional).
   e) demo/story.txt exactly as in docs/08_Demo_Story.md, and demo/quick.txt (about 15 core commands for smoke tests).
5. tests/TestFramework.h (TEST registration, CHECK, CHECK_EQ with file:line, SKIP(reason), a runner printing passed/failed/skipped and returning non-zero on failure) and tests/test_main.cpp.
6. One test file per row of docs/05_Testing.md §2. In each, write ONE example test that shows the pattern and mark it SKIP("enable when T-xx is done") if it needs unimplemented code, so ctest passes now. List the other suggested test names as TODO comments for the owner. Do NOT write the rest.
7. bench/benchmark.cpp: timing harness only (std::chrono, fixed-seed key generator, table printer, ASCII bar-chart printer) with TODO hooks; explain in comments how to measure path copying vs copy-everything (TRD §6, STATS formula).
8. Keep report/REPORT_OUTLINE.md as it is.
9. .vscode/extensions.json (ms-vscode.cpptools, ms-vscode.cmake-tools, anthropic.claude-code), .vscode/settings.json with only {"cmake.generator": "Ninja", "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"}, and .vscode/launch.json to debug chronodb and chronodb_tests with cwd = workspace folder (lldb on macOS, gdb on Windows/MinGW).
10. Build and test: cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug ; cmake --build build ; ctest --test-dir build --output-on-failure. Fix scaffolding errors only. Zero warnings; ctest passes (skips allowed). Run ./build/chronodb, type HELP, then EXIT, to show the CLI shell works.
11. Commit "T-00: project scaffold v2 (build, headers, stubs, test framework, CLI shell, demo runner)" and push.

PHASE 4 — Task tracking on GitHub
1. Ask me first, then create labels "hamza", "shivam", "farhan", "core", "insight", "power", "stretch", and milestones M0–M7 (from plan §3). Create one GitHub Issue per task T-00..T-32 from docs/03_Implementation_Plan.md §4 (title "T-xx — <outcome>", body = refs, dependencies, done-when), with the owner label, the group label and its milestone.
2. Show me the list of issue links.

PHASE 5 — Mentor mode
From now on follow CLAUDE.md strictly. Ask: "Which member are you (Hamza / Shivam / Farhan) and which task are you working on?" Then teach MENTOR_BRIEF §3.1 (persistent data structures, with the ASCII diagram of v1 and v2 sharing a subtree) and §3.2 (memory ownership options), ask one check question, and help the team record decision D-03 in docs/02_TRD.md §11 with the 7-field format.

Rules for the whole session:
- If documents conflict with each other or with my request, stop and tell me instead of guessing.
- Never use std::map, unordered_map, list, stack, queue, priority_queue, set or vector inside core or insight code.
- Remind us of the M3 gate if someone starts visual-layer work early.
- Never mark something done without building and running ctest.
- Mark anything you are unsure about as (uncertain).
```

---

## Upgrading from v1 (only if you already ran the old prompt)
First replace the old `docs/`, `CLAUDE.md`, `report/` and these root `.md` files with the new pack's versions (keep your `.git` folder and any code you wrote). Then paste:

```text
I replaced CLAUDE.md, docs/ and report/ with ChronoDB v2 documents. Re-read CLAUDE.md and every file in docs/ (including docs/08_Demo_Story.md and the MENTOR_BRIEF v2 addendum). Then:
1. List what changed between v1 and v2 that affects the existing scaffold (new headers, renumbered tasks, removed Plan B delete, new CMakeLists.txt, demo/story.txt).
2. Wait for my "continue", then update the scaffold to v2 following PHASE 3 of PROMPT_FOR_CLAUDE_CODE.md. Do not overwrite any function body that is not a TODO stub; list any file where our code conflicts with the new signatures and ask me.
3. Build, run ctest, commit "T-00: upgrade scaffold to v2", push.
4. Wait for my "continue", then close/edit the old GitHub issues and create the v2 issues T-00..T-32 (PHASE 4), asking me first.
```

---

### Useful prompts after setup
- "I'm Hamza, T-05. Teach me persistent AVL insert and the 4 rotations with ASCII diagrams, then quiz me."
- "I'm Hamza, T-16. Teach me how to print a tree sideways and how --compare decides new vs shared (MENTOR_BRIEF 3.14)."
- "I'm Shivam, T-26. Teach me Merkle hashes and the seal chain (3.16), then ask me how VERIFY ALL stays O(V + unique nodes)."
- "I'm Farhan, T-25. Quiz me on the undo/redo two-stack design (3.18) before I code it."
- "Review src/PersistentAVL.cpp: is any existing node modified anywhere? Do the complexities match TRD §6?"
- "Review my tests in tests/test_diff.cpp against docs/05_Testing.md. Which edge cases are missing?"
- "Walk through demo/story.txt with me and check every command exists and the version numbers make sense."
- "Run a mock viva on VERIFY (a module I didn't write). 8 why-questions, one at a time."
