# 01 — PRD: Product Requirements Document — ChronoDB

## 1. Metadata and ownership
- Product: ChronoDB, a time-travel key-value store (command-line)
- Course: Data Structures, FAST-NUCES Karachi, Section B
- Owners: Hamza Safdar (25k-0801), Shivam Kumar (25k-0580), M. Farhan Abid (25k-0799)
- Version: v1 draft — Updated: [date] — Reviewed by: [names, date]

## 2. Executive summary
Ordinary key-value stores overwrite values, so past states are lost. ChronoDB keeps every version of the data forever, lets a user read any past version, compare versions, undo to an old version, see a key's full timeline, and find who changed a key and why. It does this cheaply (about log n new nodes per change) using a persistent AVL tree that the team implements from scratch. The demo is a student-marks audit trail.

## 3. Problem statement
In a conventional key-value store an update destroys the old value. A user cannot audit a past state, undo a faulty update, or find who changed a record and when. Copying the whole database on every change costs O(n) per update and does not scale.

## 4. Background and context
Git, Datomic, ZFS snapshots, SQL:2011 temporal tables and Clojure's persistent collections all solve this with structural sharing, but they are large and hard to study. ChronoDB is a small, fully self-implemented version that demonstrates the core idea in a Data Structures course. See `PROPOSAL.md`.

## 5. Target users and use cases
- **Course evaluator / instructor**: runs the demo, reads the report, questions the team in the viva.
- **Team member as operator**: types commands in the CLI.
- **Demo persona — exam-records clerk**: enters marks, corrects a wrong mark, deletes a wrong record, and later must show exactly who changed what (audit trail).

Use cases: UC-1 store and update values; UC-2 read any past version; UC-3 compare two versions; UC-4 undo to an earlier state; UC-5 group several edits so they all happen or none do; UC-6 see a key's timeline; UC-7 find who last changed a key.

## 6. Goals and success metrics
| Goal | Metric | Target |
|---|---|---|
| G-1 Never lose history | Persistence test: every old version reads identically after 100,000 later updates | 100% match |
| G-2 Cheap versions | New nodes allocated per SET (measured) | ≤ ~1.44·log₂(n)+2 (AVL height bound) on average; report the measured number |
| G-3 Memory advantage | Bench: path copying vs copy-everything over 100,000 ops | Report both numbers; path copying expected to be orders of magnitude smaller |
| G-4 Correctness | All acceptance criteria AC-xx pass in `ctest` | 100% |
| G-5 No leaks | Leak checker on tests + demo | 0 bytes definitely lost |
| G-6 Demo | Scripted student-marks demo | Shows every command in < 5 minutes |

## 7. Functional requirements
Values: **strings** (a mark like `87` is stored as text). See TRD D-01 — the team must confirm.
Every successful change outside a transaction creates exactly one new version. Versions are numbered v0, v1, v2, …; v0 is the empty database.

| ID | Requirement |
|---|---|
| FR-01 | `SET key value` stores value for key in a new version (insert or update). |
| FR-02 | `GET key` returns the value in the head (latest) version, served by the hash-table fast path. |
| FR-03 | `GET key @vN` returns the value of key as it was in version N. |
| FR-04 | `DEL key` marks key as deleted in a new version; older versions still return the old value. |
| FR-05 | `RANGE lo hi [@vN]` lists all live key/value pairs with lo ≤ key ≤ hi in key order, at head or version N. |
| FR-06 | `DIFF vA vB` lists keys added, removed, and changed (old → new value) between two versions. |
| FR-07 | `ROLLBACK vN` creates a new head version whose state equals version N. No version is erased. |
| FR-08 | `BEGIN`, then several `SET`/`DEL`, then `COMMIT [message]` creates one version containing all of them; `ABORT` discards them. |
| FR-09 | `HISTORY key` prints every value the key has held, with version numbers, as a text timeline (including deletions). |
| FR-10 | `BLAME key` prints who last changed the key, in which version, when, and with what message. |
| FR-11 | `AUTHOR name` sets the author recorded on following versions (default `anonymous`). |
| FR-12 | `LOG` lists all versions: number, author, timestamp, message. |
| FR-13 | `RUN file` executes commands from a text file (used for the demo). `HELP` lists commands. `EXIT` quits. |
| FR-14 | `STATS` prints number of versions, number of keys at head, and total tree nodes allocated. |

## 8. Non-functional requirements
| ID | Requirement |
|---|---|
| NFR-01 | All core structures (dynamic array, stack, persistent AVL, hash table, version table, transaction manager, diff, change log) are written by the team. No `std::map/unordered_map/list/stack/queue/priority_queue/set` in them. |
| NFR-02 | Time complexities match TRD §6; each claim is checked against the code before the report. |
| NFR-03 | No memory leaks (leak checker clean on tests and demo). |
| NFR-04 | Builds with one command on Windows (MinGW-w64 g++ or MSVC) and macOS/Linux (clang/g++), C++17, no third-party libraries. |
| NFR-05 | 100,000+ SET operations complete without crash; the benchmark reports time and memory. |
| NFR-06 | Invalid input never crashes the program; it prints an error message starting with `ERR`. |
| NFR-07 | Keys up to at least 10,000 characters work. |

## 9. Scope and exclusions
In scope: everything in §7, a CLI, unit tests, benchmark, demo script, report.
Out of scope: saving to disk / reloading, networking, multiple users at the same time, nested transactions, a GUI, branching (two heads), garbage collection of old versions.
Stretch (only after all Tier 1 AC pass): real persistent deletion (TRD D-04 Plan B), saving to a file.

## 10. User journeys and workflows
Demo journey (student-marks audit trail):
```
AUTHOR clerk_ali
SET 25k-0801:DS 78            -> v1
SET 25k-0580:DS 91            -> v2
SET 25k-0799:DS 66            -> v3
SET 99k-0000:DS 50            -> v4 (wrong record)
AUTHOR prof_khan
SET 25k-0799:DS 76            -> v5 (mark correction)
DEL 99k-0000:DS               -> v6 (remove wrong record)
GET 25k-0799:DS @v3           -> 66
DIFF v3 v6                    -> changed 25k-0799:DS 66->76 ; removed 99k-0000:DS
BLAME 25k-0799:DS             -> v5 by prof_khan "..."
HISTORY 25k-0799:DS           -> v3: 66, v5: 76
BEGIN / SET ... / ABORT       -> head unchanged
ROLLBACK v4                   -> v7 (state of v4)
DIFF v6 v7
```

## 11. UI/UX and design references
CLI only. Prompt `chronodb[vN]> ` showing the head version (and `chronodb[vN*]> ` while a transaction is open). Outputs are plain text, one result per line. Errors start with `ERR` and explain what was wrong. `HELP` shows syntax for every command.

## 12. Dependencies, assumptions, and constraints
- Constraint: C++17, standard library for I/O, strings, timing and tests only.
- Assumption (confirm with instructor): `std::string` is allowed for keys/values. Whether `std::vector` is allowed inside core structures is uncertain — we plan our own `DynamicArray` to be safe.
- Assumption: keys compare by plain byte order (`"25k-0580" < "25k-0801"`).
- Dependency: Git + GitHub for collaboration; Claude Code as mentor.

## 13. Security, privacy, and compliance
Demo data must be fictional (no real student marks). No secrets in the repository. Repo is private until grading is done (academic integrity).

## 14. Edge cases and failure scenarios
| Situation | Expected result |
|---|---|
| GET/RANGE/DIFF on a version that does not exist | `ERR version vN does not exist (head is vH)` |
| GET a key that is absent or deleted | `(nil)` |
| DEL a key that does not exist | `ERR key not found`, no new version |
| SET a key to its current value | New version is still created (documented decision TRD D-08) |
| RANGE with lo > hi | Empty result, no error |
| DIFF vN vN | `no differences` |
| ROLLBACK v0 | New head version with empty database |
| COMMIT / ABORT without BEGIN | `ERR no open transaction` |
| BEGIN while a transaction is open | `ERR nested transactions are not supported` |
| COMMIT with no staged changes | No new version; prints `nothing to commit` |
| ROLLBACK inside a transaction | `ERR finish the transaction first` |
| Unknown command / wrong argument count | `ERR ...` + hint to use HELP |
| Empty database: GET, RANGE, HISTORY, BLAME | `(nil)` / empty / `no history` |
| Very long key (10,000 chars) | Works |

## 15. Acceptance criteria
| AC | For | Check |
|---|---|---|
| AC-01 | FR-01/02 | After `SET a 1`, `GET a` → `1`; after `SET a 2`, `GET a` → `2`. |
| AC-02 | FR-03, G-1 | After `SET a 1` (v1), `SET a 2` (v2): `GET a @v1` → `1`, `GET a @v2` → `2`, `GET a @v0` → `(nil)`. |
| AC-03 | G-1 | Persistence test: record every (key, value) of v1..v100; perform 100,000 more random SET/DEL; every recorded version still reads identically. |
| AC-04 | FR-04 | `DEL a` at v3: `GET a` → `(nil)`, `GET a @v2` → old value; `SET a 5` afterwards works (delete then re-add). |
| AC-05 | FR-05 | RANGE returns sorted live keys within [lo, hi]; lo > hi → empty; deleted keys excluded. |
| AC-06 | FR-06 | DIFF lists exactly the added/removed/changed keys; `DIFF vN vN` → no differences; DIFF of versions with different tree shapes is still correct. |
| AC-07 | FR-07 | `ROLLBACK v2` creates v(H+1) with the same reads as v2; versions after v2 still readable; `GET` (hash fast path) agrees with tree head. |
| AC-08 | FR-08 | BEGIN + 3 SETs + COMMIT → exactly one new version; BEGIN + SETs + ABORT → head version number, tree and hash table unchanged. |
| AC-09 | FR-09 | HISTORY shows every change of the key in version order, including deletions and rollbacks that changed it. |
| AC-10 | FR-10 | BLAME shows the version, author, timestamp and message of the last change to the key. |
| AC-11 | FR-02 | Hash-table GET equals tree GET at head after every command in a 100,000-operation random run. |
| AC-12 | NFR-03 | Leak checker reports 0 bytes definitely lost on the test binary and the demo run. |
| AC-13 | NFR-06 | Each edge case in §14 prints the stated result and the program keeps running. |
| AC-14 | G-6 | `RUN demo/student_marks.txt` completes and shows every command in under 5 minutes of presentation. |

## 16. Risks and open questions
- R-1 Rotations during path copying are easy to get wrong (mutating a shared node corrupts old versions). Mitigation: AC-03 test written first.
- R-2 DIFF misalignment after rotations. Mitigation: key-order walk with explicit stacks (TRD §5.6).
- R-3 Memory ownership with shared nodes. Mitigation: decision D-03 before any node code.
- R-4 Hash table drifts from head after ROLLBACK/ABORT. Mitigation: AC-11 consistency test.
- Q-1 Is `std::vector` allowed inside core structures? (ask instructor)
- Q-2 Strings or ints for values? (proposal: strings)
- Q-3 Should GET inside an open transaction see staged changes? (TRD D-06)

## 17. Review history and approvals
| Date | Reviewer(s) | Decision | Notes |
|---|---|---|---|
| [date] | Hamza, Shivam, Farhan | [agreed / changes requested] | |
