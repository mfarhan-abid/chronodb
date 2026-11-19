# 03 — Implementation Plan — ChronoDB

Turns the PRD and TRD into bounded, verifiable tasks. Owners below are a **proposal** — confirm in a team meeting and record it in §6. Every member owns at least one core module (course rule). Weeks are relative (W1 = the week you start); map them to your real deadline.

## 1. Purpose, scope, deliverables
Deliverables: working CLI (FR-01..14), test suite (AC-01..14), benchmark, demo script, report, release tag `v1.0`.
Assumption: 6 weeks available. If you have less, merge W5–W6 and drop stretch tasks.

## 2. Proposed module ownership
| Member | Core modules owned | Tasks |
|---|---|---|
| Hamza Safdar (25k-0801) | NodePool, Persistent AVL (insert, rotations, tombstone delete, real delete), Range | T-03, T-04, T-05, T-06, T-15 |
| Shivam Kumar (25k-0580) | DynamicArray, Version table, Hash table, ChangeLog (HISTORY/BLAME), Rollback | T-01, T-07, T-08, T-11, T-12 |
| M. Farhan Abid (25k-0799) | Stack, Transaction manager, Diff, CLI integration, Benchmark, Demo | T-02, T-09, T-10, T-13, T-14 |
| All | Scaffold, interface freeze, integration, report, viva prep | T-00, T-16, T-17 |

Everyone must still be able to explain every module (mock viva covers all of them).

## 3. Milestones
| Milestone | Week | Exit criteria |
|---|---|---|
| M0 Setup & contract | W1 | Repo on GitHub, all 3 can build, headers from TRD §5 agreed and committed, D-03 decided |
| M1 Foundations | W2 | DynamicArray, Stack, NodePool, AVL insert + get; AC-01, AC-02 pass; persistence test (AC-03) passes for SET only |
| M2 Versions & fast path | W3 | VersionTable, HashTable, tombstone DEL, ROLLBACK; AC-04, AC-07, AC-11 pass |
| M3 Queries & transactions | W4 | RANGE, DIFF, transactions; AC-05, AC-06, AC-08 pass |
| M4 History, CLI, demo | W5 | HISTORY, BLAME, full CLI, demo script; AC-09, AC-10, AC-13, AC-14 pass |
| M5 Release | W6 | Leak check clean (AC-12), benchmark numbers, report, mock viva, tag `v1.0` |

## 4. Task list
Template per task: ID — outcome | PRD/TRD refs | depends on | files | done when (acceptance) | tests/evidence.

**T-00 — Scaffold & interface freeze (All, W1)**
Refs: TRD §4, §5. Files: whole tree, headers, stub .cpp, CMakeLists, TestFramework.h. Claude Code may generate this scaffold (non-core).
Done when: `cmake --build` succeeds on all three laptops, `ctest` runs (stub tests may be skipped), headers reviewed and frozen, D-03 recorded.

**T-01 — DynamicArray<T> (Shivam, W1–W2)**
Refs: NFR-01, TRD §5.1. Files: `include/chronodb/DynamicArray.h`, `tests/test_dynamic_array.cpp`.
Done when: push_back/indexing/size/clear work; copy is deep; no leaks; growth doubling. Tests: empty, 1 element, 1,000,000 pushes, copy then modify copy.

**T-02 — Stack<T> (Farhan, W1–W2)**
Refs: TRD §5.1. Files: `Stack.h`, `tests/test_stack.cpp`. Done when: LIFO order, top on empty is guarded (assert), no leaks.

**T-03 — NodePool + AVLNode (Hamza, W2)** — depends T-01
Refs: D-03, TRD §5.2, §7. Done when: `make` builds nodes with correct height; destructor frees all; `allocated()` counts.

**T-04 — Persistent AVL insert + get (Hamza, W2)** — depends T-03
Refs: FR-01, FR-03, TRD §5.3. Done when: all four rotation cases (LL, RR, LR, RL) tested; inserting into version A leaves A unchanged; height stays ≤ 1.44·log₂(n+2). Evidence: AC-01, AC-02, AC-03 (SET-only version).

**T-05 — Tombstone delete (Hamza, W3)** — depends T-04
Refs: FR-04, D-04 Plan A. Done when: AC-04 passes; delete absent key returns found=false.

**T-06 — Range query (Hamza, W4)** — depends T-04
Refs: FR-05, TRD §6. Done when: AC-05 passes; count of nodes visited in a test is close to log n + k.

**T-07 — VersionTable (Shivam, W2–W3)** — depends T-01
Refs: FR-03, FR-07, FR-12, TRD §5.4. Done when: v0 exists; nonexistent version handled; info() returns author/message/timestamp.

**T-08 — HashTable (Shivam, W3)** — depends T-01
Refs: FR-02, D-10, TRD §5.5. Done when: put/get/erase/resize tested with 100,000 keys; load factor stays ≤ 0.75; a test with forced collisions still correct.

**T-09 — TransactionManager (Farhan, W4)** — depends T-02, T-04, T-07, T-08
Refs: FR-08, D-06, TRD §5.7. Done when: AC-08 passes, including "ABORT leaves head, tree and hash untouched"; nested BEGIN rejected.

**T-10 — Diff (Farhan, W4)** — depends T-02, T-04
Refs: FR-06, TRD §5.6. Done when: AC-06 passes, including two versions whose tree shapes differ due to rotations; `DIFF vN vN` returns nothing; nodes visited counted in a test to support the complexity claim.

**T-11 — Rollback + hash consistency (Shivam, W3–W4)** — depends T-07, T-08 (and T-10 if D-05 = apply diff)
Refs: FR-07, D-05, invariant H-1. Done when: AC-07 and AC-11 pass.

**T-12 — ChangeLog, HISTORY, BLAME (Shivam, W5)** — depends T-07, D-09
Refs: FR-09, FR-10. Done when: AC-09, AC-10 pass, including rollback events.

**T-13 — ChronoDB facade + CLI (Farhan, W5)** — depends on all modules
Refs: FR-11..14, PRD §14, TRD §5.8. Done when: every PRD §14 edge case gives the stated output (AC-13); `RUN` works.

**T-14 — Benchmark + demo script (Farhan, W5–W6)**
Refs: G-2, G-3, G-6. Files: `bench/benchmark.cpp`, `demo/student_marks.txt`. Done when: prints nodes allocated and time for path copying vs copy-everything over 100,000 ops (copy-everything may be estimated as n nodes per op if too slow — state the method); demo runs under 5 minutes (AC-14).

**T-15 — (Stretch) Real persistent delete, Plan B (Hamza, W6)** — only if M4 is done
Refs: D-04 Plan B. Done when: two-children case via in-order successor, rebalancing, all AVL tests pass with removeReal.

**T-16 — Leak check, report, member-module table (All, W6)**
Refs: AC-12, `06_Deployment.md`, `report/REPORT_OUTLINE.md`. Done when: leak report clean and saved; every complexity in the report re-checked against code.

**T-17 — Mock viva (All, W6)**
Claude Code runs a mock viva per CLAUDE.md §3.7 on modules each member did NOT write.

## 5. Dependency graph
```
T-00 -> T-01 -> T-03 -> T-04 -> T-05
          |              |  \-> T-06
          |              \-> T-10 <- T-02
          +-> T-07 -> T-11 <- T-08
          |     \-> T-12
T-02, T-04, T-07, T-08 -> T-09
all -> T-13 -> T-14 -> T-16 -> T-17
```

## 6. Progress tracking
Use GitHub Issues (one per task ID, assigned to the owner) or this table. Update weekly.
| Task | Owner | Status (todo / doing / review / done) | PR link | Notes |
|---|---|---|---|---|
| T-00 | All | todo | | |
| T-01 | Shivam | todo | | |
| T-02 | Farhan | todo | | |
| T-03 | Hamza | todo | | |
| T-04 | Hamza | todo | | |
| T-05 | Hamza | todo | | |
| T-06 | Hamza | todo | | |
| T-07 | Shivam | todo | | |
| T-08 | Shivam | todo | | |
| T-09 | Farhan | todo | | |
| T-10 | Farhan | todo | | |
| T-11 | Shivam | todo | | |
| T-12 | Shivam | todo | | |
| T-13 | Farhan | todo | | |
| T-14 | Farhan | todo | | |
| T-15 | Hamza | todo | | stretch |
| T-16 | All | todo | | |
| T-17 | All | todo | | |

## 7. Risks
See PRD §16. Biggest schedule risk: T-04 (rotations with path copying) blocks almost everything — start it in W2 day 1 and write the persistence test first.
