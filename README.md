# ChronoDB — A Time-Travel Key-Value Store

ChronoDB is a command-line key-value store written in C++17 in which nothing is ever overwritten. Every change (SET, DEL, ROLLBACK, or a committed transaction) creates a new immutable version, and every earlier version stays readable (`GET key @vN`). Versions share unchanged data through a persistent AVL tree built with path copying, so each new version costs about log n new nodes instead of a full copy. On top of this, ChronoDB offers a hash-table fast path for the latest value, range queries, DIFF between versions, ROLLBACK, BEGIN/COMMIT/ABORT transactions, and a per-key HISTORY and BLAME, demonstrated with a student-marks audit trail. Every core data structure is implemented by the team from scratch.

Data Structures final project — FAST-NUCES Karachi, Section B.

## Team
| Roll no. | Name |
|---|---|
| 25k-0801 | Hamza Safdar |
| 25k-0580 | Shivam Kumar |
| 25k-0799 | M. Farhan Abid |

## Build, run, test
Requirements: a C++17 compiler (g++ / clang / MSVC), CMake ≥ 3.16, Ninja. No third-party libraries.

macOS / Linux:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/chronodb
```
Windows (MSYS2 UCRT64 g++ + Ninja):
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
.\build\chronodb.exe
```
Release build for the benchmark:
```
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
./build-release/chronodb_bench
```
Demo: start `chronodb` from the project folder, then type `RUN demo/student_marks.txt`.

## Member-to-module table
(Proposed in [docs/03_Implementation_Plan.md](docs/03_Implementation_Plan.md) §2 — confirm in a team meeting.)

| Member | Core modules owned | Tasks |
|---|---|---|
| Hamza Safdar (25k-0801) | NodePool, Persistent AVL (insert, rotations, tombstone delete, real delete), Range | T-03, T-04, T-05, T-06, T-15 |
| Shivam Kumar (25k-0580) | DynamicArray, Version table, Hash table, ChangeLog (HISTORY/BLAME), Rollback | T-01, T-07, T-08, T-11, T-12 |
| M. Farhan Abid (25k-0799) | Stack, Transaction manager, Diff, CLI integration, Benchmark, Demo | T-02, T-09, T-10, T-13, T-14 |
| All | Scaffold, interface freeze, integration, report, viva prep | T-00, T-16, T-17 |

## Documents
- [CLAUDE.md](CLAUDE.md) — mentor rules for Claude Code
- [docs/00_Overview.md](docs/00_Overview.md) — lifecycle map and document status
- [docs/PROPOSAL.md](docs/PROPOSAL.md) — approved course proposal
- [docs/MENTOR_BRIEF.md](docs/MENTOR_BRIEF.md) — full mentor brief
- [docs/01_PRD.md](docs/01_PRD.md) — product requirements (FR, NFR, AC)
- [docs/02_TRD.md](docs/02_TRD.md) — technical design, interfaces, decisions
- [docs/03_Implementation_Plan.md](docs/03_Implementation_Plan.md) — tasks, owners, milestones
- [docs/04_Implementation.md](docs/04_Implementation.md) — coding rules and workflow
- [docs/05_Testing.md](docs/05_Testing.md) — test plan
- [docs/06_Deployment.md](docs/06_Deployment.md) — build, release, submission
- [docs/07_Glossary.md](docs/07_Glossary.md) — terms
- [report/REPORT_OUTLINE.md](report/REPORT_OUTLINE.md) — final report outline
- [VS_CODE_SETUP_AND_ROADMAP.md](VS_CODE_SETUP_AND_ROADMAP.md) — tool setup and week-by-week roadmap
