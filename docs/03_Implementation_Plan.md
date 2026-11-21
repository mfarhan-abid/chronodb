# 03 — Implementation Plan — ChronoDB (v2)

Turns the PRD and TRD into bounded, verifiable tasks. Owners are a **proposal**; confirm them in a team meeting and record that in §6. Weeks are relative (W1 = the week you start). The plan assumes 8 weeks; if you have less, cut M6 polish first, then T-19 PLAY and T-18 HTML (keep the DOT export).

**Golden rule: the core comes first.** Nobody starts the visual layer (M4) until the M3 gate passes. Pretty output on a buggy tree loses more marks than it gains.

## 1. Deliverables
CLI with FR-01..28, test suite AC-01..26, benchmark, story demo, report, release tag `v1.0`.

## 2. Module ownership (balanced: about 10 tasks each, each person owns core and visible features)
| Member | Core | Insight / power features |
|---|---|---|
| **Hamza Safdar** (25k-0801) | NodePool, Persistent AVL (insert, rotations, tombstones, range, prefix) | PointerSet, TREE / --compare, TRACE, EXPORT, PLAY, benchmark |
| **Shivam Kumar** (25k-0580) | DynamicArray, Merkle/FNV-1a, VersionTable + Clock, HashTable, Rollback consistency, ChangeLog | HASHVIZ, time query, tags, VERIFY/TAMPER, (stretch) branches |
| **M. Farhan Abid** (25k-0799) | Stack, Diff, Transactions, ChronoDB facade + CLI | STATS meter, coloured DIFF + LOG --graph, UNDO/REDO, smart prompt + did-you-mean, story demo |

Everyone must be able to explain every module (the mock viva covers all of them).

## 3. Milestones
| Milestone | Week | Exit criteria (all on `main`, `ctest` green) |
|---|---|---|
| M0 Setup & contract | W1 | Repo on GitHub, all 3 build; headers frozen; D-03 decided |
| M1 Foundations | W2 | T-01..T-05: AC-01, AC-02, persistence test (SET only) |
| M2 Versions & fast path | W3 | T-06, T-08, T-09, T-12: AC-04, AC-07, AC-11 |
| **M3 Core complete (GATE)** | W4 | T-07, T-10, T-11, T-13, T-14: AC-03, AC-05, AC-06, AC-08, AC-09, AC-10, AC-13 (core rows) |
| M4 Visual layer | W5 | T-15, T-16, T-17, T-20, T-21, T-22: AC-15, AC-16, AC-19, AC-26 |
| M5 Power features | W6 | T-18, T-19, T-23..T-27: AC-17, AC-18, AC-20..AC-25 |
| M6 Story & polish | W7 | T-28, T-29: AC-14, benchmark numbers |
| M7 Release | W8 | T-30, T-31: AC-12, report, mock viva, tag `v1.0` |

## 4. Task list
Format: **ID — outcome (owner, week)** · refs · depends on · done when.

### Core
- **T-00 — Scaffold & interface freeze (All, W1)** · TRD §4–5 · — · builds on all 3 laptops; headers reviewed and frozen; D-03 recorded. Claude Code generates this (non-core only).
- **T-01 — DynamicArray<T> (Shivam, W1–2)** · NFR-01, TRD §5.1 · T-00 · push/pop/index/clear, deep copy, doubling growth, no leaks; tests with 0, 1 and 1,000,000 elements.
- **T-02 — Stack<T> (Farhan, W1–2)** · TRD §5.1 · T-00 · LIFO, guarded top/pop on empty, no leaks.
- **T-03 — FNV-1a + Merkle functions (Shivam, W2)** · FR-25, D-12, TRD §5.2 · T-00 · known FNV-1a test vectors pass (e.g. the empty string gives the offset basis); nodeHash changes if any field changes; seal chains.
- **T-04 — NodePool + AVLNode (Hamza, W2)** · D-03, TRD §5.2 · T-01, T-03 · `make` sets height, bornIn and hash; destructor frees everything; `allocated()` counts.
- **T-05 — Persistent AVL insert + get with trace hooks (Hamza, W2)** · FR-01/03/16, TRD §5.3–5.4 · T-04 · all 4 rotations tested; the old root is unchanged after insert; TraceSink receives events; node count is the same with trace on and off.
- **T-06 — Tombstone DEL (Hamza, W3)** · FR-04, D-04 · T-05 · AC-04.
- **T-07 — RANGE + KEYS prefix (Hamza, W4)** · FR-05/23 · T-05 · AC-05, AC-23; nodes visited close to log n + k.
- **T-08 — VersionTable + Clock + seals + binary search (Shivam, W3)** · FR-03/07/12/20/25, TRD §5.5 · T-01, T-03 · v0 exists; atOrBefore passes AC-20 cases; firstBrokenSeal works.
- **T-09 — HashTable (Shivam, W3)** · FR-02, D-10, TRD §5.6 · T-01, T-03 · 100,000 keys; load ≤ 0.75; forced-collision test; longestChain/bucket access for HASHVIZ.
- **T-10 — Diff + DiffStats (Farhan, W4)** · FR-06, TRD §5.7 · T-02, T-05 · AC-06, including different shapes and after rollback; stats are correct on a small hand-checked case.
- **T-11 — TransactionManager (Farhan, W4)** · FR-08, D-06 · T-02, T-05, T-08, T-09 · AC-08.
- **T-12 — Rollback + hash consistency (Shivam, W3–4)** · FR-07, D-05, invariant H-1 · T-08, T-09 (T-10 if D-05 = diff) · AC-07, AC-11.
- **T-13 — ChangeLog, HISTORY, BLAME (Shivam, W4)** · FR-09/10, D-09 · T-08 · AC-09, AC-10 (events for ROLLBACK included).
- **T-14 — ChronoDB facade + core CLI commands (Farhan, W4)** · FR-01..14 (STATS basic), TRD §5.10–5.11 · all core · core rows of AC-13; version references `vN`/`@vN`/`@head`.

### Insight (visual) layer
- **T-15 — PointerSet (open addressing) (Hamza, W5)** · TRD §5.4 · T-01 · insert/contains with 1,000,000 pointers; resize; tombstone-free linear probing explained in comments.
- **T-16 — TreePrinter: TREE and --compare (Hamza, W5)** · FR-15 · T-05, T-15 · AC-15 golden text; 63-node cap.
- **T-17 — TRACE output sink (Hamza, W5)** · FR-16, D-16 · T-05 · AC-16 golden text for RR and LR cases.
- **T-18 — EXPORT .dot and .html (Hamza, W6)** · FR-17 · T-15 · AC-17; screenshot of the HTML in the report.
- **T-19 — PLAY time-lapse (Hamza, W6)** · FR-18 · T-16 · AC-18.
- **T-20 — HASHVIZ (Shivam, W5)** · FR-19 · T-09 · AC-19.
- **T-21 — STATS memory meter (Farhan, W5)** · FR-14 · T-08 · AC-26 (hand-computed small case).
- **T-22 — Coloured DIFF + LOG --graph (Farhan, W5)** · FR-06/12/27 · T-10 · golden text with COLOR OFF; colours checked by eye.

### Power features
- **T-23 — Time query + CLOCK command (Shivam, W6)** · FR-20, D-13 · T-08 · AC-20; `@"time"` parsing errors handled.
- **T-24 — Tags (Shivam, W6)** · FR-21 · T-09, T-14 · AC-21; tags shown in LOG and the prompt.
- **T-25 — UNDO / REDO (Farhan, W6)** · FR-22, D-15 · T-02, T-12 · AC-22, and AC-11 still holds.
- **T-26 — VERIFY + TAMPER (Shivam, W6)** · FR-25/26, D-17 · T-03, T-08, T-15 · AC-25; VERIFY ALL uses PointerSet so shared nodes are checked once.
- **T-27 — Smart prompt + did-you-mean (Farhan, W6)** · FR-24/27 · T-14 · AC-24; the edit-distance DP is written by Farhan.

### Story, release
- **T-28 — Story demo (Farhan leads, all write lines, W7)** · FR-28, `08_Demo_Story.md` · everything · AC-14; rehearsed and timed twice.
- **T-29 — Benchmark (Hamza, W7)** · G-2, G-3, NFR-05 · T-05, T-21 · Release build table: nodes and time, path copying vs copy-everything, at n = 1k, 10k, 100k; an ASCII bar chart printed.
- **T-30 — Leak check + report (All, W8)** · AC-12, report outline · — · clean leak report saved; every complexity in the report re-checked against the code.
- **T-31 — Mock viva (All, W8)** · CLAUDE.md §3 · — · each member passes a mock viva on two modules they did not write.

## 5. Dependency graph
```
T-00 ─► T-01 ─► T-03 ─► T-04 ─► T-05 ─┬─► T-06
          │       │                   ├─► T-07
          │       │                   ├─► T-10 ◄─ T-02 ─► T-11 ─► T-25
          │       └─► T-08 ─┬─► T-12 ◄┘           T-09 ─► T-20
          │                 ├─► T-13              T-08 ─► T-21, T-23, T-26
          └─► T-09 ─────────┘
 T-05 ─► T-15 ─► T-16 ─► T-19      T-05 ─► T-17      T-15 ─► T-18, T-26
 all core ─► T-14 ─► T-22, T-24, T-27 ─► T-28 ─► T-29 ─► T-30 ─► T-31
```

## 6. Progress tracking
GitHub Issues: one per task, labelled with the owner (created by Claude Code in Phase 4). Weekly 20-minute sync: each member shows `ctest` passing and demos their newest command.

| Task | Owner | Status | PR | Notes |
|---|---|---|---|---|
| T-00 | All | doing | | D-03 recorded; headers still to be confirmed by Hamza + Shivam | | |
| T-01 | Shivam | done | | |
| T-02 | Farhan | done | | |
| T-03 | Shivam | done | | |
| T-04 | Hamza | done | | |
| T-05 | Hamza | done | | |
| T-06 | Hamza | done | | |
| T-07 | Hamza | done | | |
| T-08 | Shivam | done | | |
| T-09 | Shivam | done | | |
| T-10 | Farhan | done | | |
| T-11 | Farhan | done | | |
| T-12 | Shivam | done | | |
| T-13 | Shivam | done | | |
| T-14 | Farhan | done | | |
| T-15 | Hamza | done | | |
| T-16 | Hamza | done | | |
| T-17 | Hamza | done | | |
| T-18 | Hamza | done | | |
| T-19 | Hamza | done | | |
| T-20 | Shivam | done | | |
| T-21 | Farhan | done | | |
| T-22 | Farhan | done | | |
| T-23 | Shivam | done | | |
| T-24 | Shivam | done | | |
| T-25 | Farhan | done | | |
| T-26 | Shivam | done | | |
| T-27 | Farhan | done | | |
| T-28 | Farhan + all | done | | |
| T-29 | Hamza | done | | |
| T-30 | All | review | | leak check saved (report/leak_check.txt); report draft report/REPORT.md | | |
| T-31 | All | todo | | |

## 7. Risks
- T-05 (rotations with path copying) blocks almost everything: start it on day 1 of W2 and write the persistence test first.
- Feature creep: if M3 slips by more than a week, drop T-19, T-18 HTML and T-32.
- Golden-text tests break whenever formatting changes: freeze the TREE/TRACE formats at the end of W5.

## 8. GUI tasks (added in GUI-01)
| Task | Outcome | Driver |
|---|---|---|
| GUI-01 | Backup tag `v1.0-console`; remove branches and `LOG --graph`; singular counts; docs updated | Farhan |
| GUI-02 | Window, fonts, theme, glass, widgets, motion, scrolling page + sticky top bar | Farhan |
| GUI-03 | Overview: hero wordmark + tree (Hamza), left key card + toolbar + bottom row (Farhan), version list (Shivam) | All |
| GUI-04 | Time Travel section | Shivam |
| GUI-05 | Under the Hood: tree view, insert step player, memory | Hamza |
| GUI-06 | Integrity section | Shivam |
| GUI-07 | Guided Demo section | Farhan (scene text by all) |
| GUI-08 | Polish, keyboard, responsiveness, manual tests, screenshots, docs | All |
