# ChronoDB

**A key-value store that never forgets, and draws its own data structures while it works.**

[![build](https://github.com/mfarhan-abid/chronodb/actions/workflows/build.yml/badge.svg)](https://github.com/mfarhan-abid/chronodb/actions/workflows/build.yml)

![Inserting a key step by step: only the changed path is copied, the rest of the tree is shared. Then a forged version is caught.](docs/images/demo.gif)

Led by [M. Farhan Abid](https://github.com/mfarhan-abid), with Hamza Safdar and Shivam Kumar.

Every `SET` creates a new immutable version instead of overwriting the old one. You can read any past version by number, tag or clock time, see who changed a value, and check whether history was forged. It is written in C++17, and the core uses no STL containers and no third-party libraries.

## Who changed the mark?

At 23:47 someone edits a student's mark. This is real output, with the prompts shortened:

```
> SET marks:sara 96
OK v4 created
> GET marks:sara @"2026-11-20 18:00"
66
> BLAME marks:sara
v4 by night_user at 2026-11-20 23:48: "SET marks:sara" -> 96
> DIFF v3 v4
~ marks:sara   66 -> 96
> ROLLBACK v3
OK v5 created = state of v3 (0 new nodes)
```

The rollback is a new version too, so the late-night edit stays in the history.

## Keeping every version is cheap

Versions share unchanged data through a persistent AVL tree. An update copies only the path from the root to the changed key, about log n nodes, and points to the old nodes for everything else.

| SETs | Nodes, path copying | Nodes, copying everything | Difference | Time, path copying |
|---:|---:|---:|---:|---:|
| 1,000 | 9,356 | 368,674 | 39× | 1.5 ms |
| 10,000 | 127,919 | 36,962,978 | 289× | 12.9 ms |
| 100,000 | 1,610,239 | 3,685,137,268 | 2,289× | 131.1 ms |

Release build on an Apple M5, fixed seed. The copy-everything column was measured at 1,000 SETs and calculated for the larger sizes. Run `chronodb_bench` to get your own numbers.

## Try it

You need a C++17 compiler, CMake 3.16 or newer, and Ninja. The first build downloads Dear ImGui and GLFW for the desktop app.

```bash
git clone https://github.com/mfarhan-abid/chronodb.git
cd chronodb
cmake -S . -B build -G Ninja
cmake --build build
./build/chronodb_gui
```

Click **Watch the demo** in the top bar for a 49-second tour. For the console version, run `./build/chronodb` and type `DEMO`.

Run both from the project folder, because they load fonts and the demo story from there. On Windows, use MSYS2 UCRT64 with g++ and add `.exe` to the program names.

## What it can do

| | Commands |
|---|---|
| **Travel in time** | `GET key @v3`, `@tag` or `@"2026-11-20 18:00"`, `ROLLBACK`, `UNDO`, `REDO`, `TAG` |
| **Investigate** | `HISTORY`, `BLAME`, `DIFF`, `LOG` |
| **Change safely** | `BEGIN`, `COMMIT`, `ABORT`: a transaction becomes one version or nothing |
| **Query** | `RANGE lo hi`, `KEYS prefix*`, and a hash table for fast reads of the latest value |
| **See inside** | `TREE --compare` (new and shared nodes), `TRACE` (every copy and rotation), `PLAY`, `HASHVIZ`, `STATS`, `EXPORT` to HTML or Graphviz |
| **Detect tampering** | `VERIFY` checks a chain of Merkle seals |

![ChronoDB desktop app](report/screens/01_overview.png)

The desktop app covers the same database in five sections: Overview, Time Travel, Under the Hood, Integrity and Guided Demo. More [screenshots](report/screens/).

## How it works

| Structure | Job |
|---|---|
| [Persistent AVL tree](src/PersistentAVL.cpp) | Holds the contents of every version, using path copying |
| [Version table](src/VersionTable.cpp) | Finds a version by number, tag, or time (binary search) |
| [Hash table](src/HashTable.cpp) | Reads the latest value without walking the tree |
| [Merkle hashes](src/Merkle.cpp) | Seal each version together with the one before it |
| [Diff](src/Diff.cpp) | Skips subtrees that two versions share |
| [Node pool](src/NodePool.cpp) | Owns every node, so shared nodes are freed exactly once |

The [technical design](docs/02_TRD.md) explains the decisions and complexities, and the [report](report/REPORT.md) covers the benchmark and testing.

## Limits

ChronoDB is a learning project, not a production database.

- Data lives in memory only. Nothing is saved to disk.
- Seals use FNV-1a, which catches simple edits but is not cryptographic and won't stop a determined attacker.
- `DEL` marks a key as deleted and keeps its node, so memory only grows during a run.

## Development

```bash
ctest --test-dir build --output-on-failure
```

There are 181 tests. Useful build options:

| Option | Effect |
|---|---|
| `-DCHRONODB_GUI=OFF` | Console, tests and benchmark only, with nothing to download |
| `-DCHRONODB_DEMO_TOOLS=OFF` | Removes `TAMPER`, the demo command that forges a version |
| `-DCHRONODB_ASAN=ON` | AddressSanitizer and UBSan (macOS and Linux) |

For benchmarks, add `-DCMAKE_BUILD_TYPE=Release` and run `chronodb_bench` from that build folder.

## Team and how it was built

**[M. Farhan Abid](https://github.com/mfarhan-abid), project lead.** Set up the project, managed the work and directed the implementation of every module.

**Shivam Kumar:** testing with data.

**Hamza Safdar:** project pitch.

ChronoDB is a Data Structures course project from FAST-NUCES Karachi. Claude Code wrote most of the implementation, tests and desktop interface under the lead's direction. The [report](report/REPORT.md) describes this in detail.

## License

[MIT](LICENSE). The bundled fonts keep their own licenses, which are in [gui/assets/fonts](gui/assets/fonts/).

<details>
<summary>All project documents</summary>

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

</details>
