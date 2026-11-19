# Prompt to paste into Claude Code (VS Code)

Open the folder `dsa/final dsa project` in VS Code (it must already contain this pack), open the Claude Code panel, and paste everything inside the box below as your first message.

---

```text
You are working in the folder "final dsa project" (inside my "dsa" folder). It contains our AI-DLC document pack for ChronoDB, our Data Structures final project (C++17, team of 3).

READ FIRST, in this order: CLAUDE.md, docs/00_Overview.md, docs/PROPOSAL.md, docs/MENTOR_BRIEF.md, docs/01_PRD.md, docs/02_TRD.md, docs/03_Implementation_Plan.md, docs/04_Implementation.md, docs/05_Testing.md, docs/06_Deployment.md, docs/07_Glossary.md.
These documents are the source of truth. CLAUDE.md defines your role: you are our MENTOR, not the author. You may generate NON-core scaffolding only. You must NOT implement the core logic of DynamicArray, Stack, NodePool, PersistentAVL, HashTable, VersionTable, ChangeLog, TransactionManager or Diff. Their bodies stay as TODO stubs that we write ourselves.

Work in the phases below. At the end of EACH phase, show me a short summary of what you did and STOP until I reply "continue". Ask before any command that changes GitHub.

PHASE 0 — Understand and check tools
1. In at most 12 lines, summarise ChronoDB, the module list, and your mentor rules, so I can confirm you understood.
2. Detect my OS. Run and report: git --version, g++ --version (or clang++ --version / cl), cmake --version, ninja --version, gh --version, gh auth status, and git config user.name / user.email.
3. If anything is missing, tell me exactly how to install it using VS_CODE_SETUP_AND_ROADMAP.md Part A, and wait.

PHASE 1 — Local git repository
1. git init with branch "main" in THIS folder (do not create another nested folder).
2. Create .gitignore (build/, build-*/, *.exe, *.o, *.obj, *.pdb, .DS_Store, Thumbs.db, .cache/, compile_commands.json, .vscode/*.log).
3. Create README.md: project title, one-paragraph description, team members, build/run/test commands from docs/06_Deployment.md, a member-to-module table copied from docs/03_Implementation_Plan.md §2, and a link list to docs/.
4. Commit: "T-00: add AI-DLC documents (PRD, TRD, plan, testing, deployment)".

PHASE 2 — GitHub repository
1. Ask me to confirm, then run: gh repo create chronodb --private --source . --remote origin --push
   (If the name is taken, propose "chronodb-dsa" and ask.)
2. Show me the repo URL. Remind me to add my two teammates under Settings -> Collaborators.

PHASE 3 — Scaffold (non-core only), exactly as TRD §4
1. CMakeLists.txt: copy EXACTLY the one in docs/06_Deployment.md §2.
2. include/chronodb/*.h: one header per TRD §5 component, using the draft signatures from TRD §5 (they are a draft contract we will review together; do not invent extra public functions). Each function gets a one-line doc comment with its purpose and its target complexity from TRD §6. Include guards or #pragma once.
3. src/*.cpp and the header-only templates (DynamicArray.h, Stack.h): stub bodies only, in the form
      // TODO(<owner>, T-xx): <what must be implemented, 1-3 lines, referencing the TRD section>
   followed by the simplest placeholder return so it compiles. Owners come from docs/03_Implementation_Plan.md §2. NO real algorithm code.
4. src/main.cpp and src/CommandParser.cpp: you MAY fully write the REPL loop (prompt "chronodb[vN]> "), reading lines, the tokenizer (supports double-quoted strings, case-insensitive command names, parsing "@v12"/"v12"), argument-count validation, HELP text, RUN <file>, EXIT, and printing. Each command calls the matching ChronoDB facade method. ChronoDB facade methods are stubs returning Status{false, "ERR not implemented yet (T-xx)"}.
5. tests/TestFramework.h: a tiny self-written framework (TEST(name) registration, CHECK, CHECK_EQ with file:line on failure, SKIP(reason), a runner that prints passed/failed/skipped and returns non-zero on any failure). tests/test_main.cpp runs all tests.
6. One test file per row of docs/05_Testing.md §2. In each file write ONE example test that shows the pattern; mark it SKIP("enable when T-xx is done") if it depends on unimplemented code, so ctest passes now. List the remaining suggested test names as TODO comments for the owner. Do NOT write the rest.
7. bench/benchmark.cpp: timing harness only (std::chrono, a fixed-seed random key generator, a results table printer) with TODO calls where our code plugs in; describe the copy-everything vs path-copying measurement from TRD §6 in comments.
8. demo/student_marks.txt: the student-marks audit-trail script from PRD §10 with fictional data, plus BEGIN/ABORT, RANGE, LOG and STATS lines, commented so it runs in under 5 minutes.
9. report/REPORT_OUTLINE.md: keep the existing file if present.
10. .vscode/extensions.json (recommend ms-vscode.cpptools, ms-vscode.cmake-tools, anthropic.claude-code), .vscode/settings.json with only {"cmake.generator": "Ninja", "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"}, and .vscode/launch.json to debug chronodb and chronodb_tests with the cwd set to the workspace folder (gdb on Windows/MinGW, lldb on macOS).
11. Build and test: cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug ; cmake --build build ; ctest --test-dir build --output-on-failure. Fix only scaffolding errors. Everything must compile with zero warnings and ctest must pass (skips allowed).
12. Commit "T-00: project scaffold (build, headers, stubs, test framework, CLI shell)" and push.

PHASE 4 — Task tracking on GitHub
1. Ask me first, then create GitHub labels "hamza", "shivam", "farhan", "stretch" and one GitHub Issue per task T-00..T-17 from docs/03_Implementation_Plan.md §4 (title "T-xx — <outcome>", body = refs, dependencies, done-when, tests), labelled with the owner.
2. Show me the list of issue links.

PHASE 5 — Switch to mentor mode
From now on follow CLAUDE.md strictly. Ask me: "Which member are you (Hamza / Shivam / Farhan) and which task are you working on?" Then teach MENTOR_BRIEF §3.1 (persistent data structures, with the ASCII diagram of v1 and v2 sharing a subtree) and §3.2 (memory ownership options), ask me one check question, and help the team record decision D-03 in docs/02_TRD.md §11 using the 7-field decision-record format.

General rules for the whole session:
- If any document conflicts with another or with what I ask, stop and tell me instead of guessing.
- Never use std::map, unordered_map, list, stack, queue, priority_queue, set or vector inside core structures.
- Never mark something done that you did not verify by building and running ctest.
- Mark anything you are unsure about as (uncertain).
```

---

### After Phase 5, useful follow-up prompts
- "I'm Hamza, T-04. Teach me persistent AVL insert and the 4 rotation cases with ASCII diagrams, then quiz me."
- "Review src/PersistentAVL.cpp: any place where an existing node is modified? Check complexity against TRD §6."
- "I'm Shivam, T-11. Ask me how ROLLBACK should update the hash table (D-05), then discuss rebuild vs apply diff."
- "Review my tests in tests/test_diff.cpp against docs/05_Testing.md — which edge cases are missing?"
- "Audit report/ for every complexity claim and check each one against the code."
- "Run a mock viva for me on the TransactionManager (a module I did not write). 8 why-questions, one at a time."
