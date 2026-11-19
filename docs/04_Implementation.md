# 04 — Implementation Guide — ChronoDB

## Before you start a task
- Read the PRD requirements and AC for your task ID, the TRD section for your module, and the task entry in `03_Implementation_Plan.md`.
- Open Claude Code, say who you are and which task (e.g. "Hamza, T-04"). Ask it to teach the concept first (MENTOR_BRIEF §3 order), answer its check question, then write code yourself.
- If a requirement is missing or conflicting, raise it in the team chat and fix the PRD/TRD first. Do not guess in code.

## Implement the changes
1. `git checkout main && git pull`, then `git checkout -b <name>/T-xx-short-name`.
2. Write the test for the behaviour first (at least the AC case), watch it fail.
3. Implement in small steps. Build and run `ctest` after each step.
4. Commit often: `git commit -m "T-04: add LL and RR rotations"`.
5. Ask Claude Code to review: "Review src/PersistentAVL.cpp for persistence bugs and complexity" — fix what it finds yourself.
6. Push and open a pull request; another member reviews and merges.

## Coding standards
- C++17. Compile with warnings on (`-Wall -Wextra -Wpedantic` / `/W4`); keep zero warnings.
- One class per header in `include/chronodb/`, implementation in `src/`. Templates stay header-only.
- Names: `PascalCase` types, `camelCase` functions/variables, `UPPER_CASE` constants.
- Every public function has a one-line comment with what it does and its time complexity.
- Nodes are immutable: never `const_cast` an `AVLNode`. Any function that "changes" a tree returns a new root.
- No `std::map/unordered_map/list/stack/queue/priority_queue/set` (and no `std::vector`, D-07) in core code. Allowed: `std::string`, `<iostream>`, `<fstream>`, `<sstream>`, `<chrono>`, `<ctime>`, `<iomanip>`, `<cassert>`, `<cstdint>`, `<cstddef>`, `<utility>`, `<thread>` (PLAY delay only), `<random>` (tests/bench).
- Classes that own memory follow the rule of three (destructor, copy constructor, copy assignment) or delete copying.
- No `using namespace std;` in headers.
- No global mutable state except in `main.cpp`.
- **Core never prints.** Only the interface layer touches `std::cout`; insight modules write to an `std::ostream&` parameter; the core reports progress only through `TraceSink*`.
- **All colour goes through `Ansi`**, so `COLOR OFF` gives clean text for golden tests.
- **Visual commands are read-only**: TREE, TRACE, EXPORT, PLAY, HASHVIZ, STATS, VERIFY must not create versions or nodes (except TAMPER, demo builds only).
- Freeze the TREE/TRACE/DIFF text formats at the end of W5; after that, a format change must update the golden tests in the same PR.

## Validate your work
- `cmake --build build && ctest --test-dir build --output-on-failure` passes.
- Your AC from the PRD passes; nobody else's tests broke.
- For the AVL, hash table, and transaction tasks: run the leak checker on the test binary (see `06_Deployment.md`).

## Completion (put this in the PR description)
- Task ID and what changed.
- Tests added and the `ctest` result.
- Complexity of each new public function and whether it matches TRD §6.
- Known limitations or follow-up work.
