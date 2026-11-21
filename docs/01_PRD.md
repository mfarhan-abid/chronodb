# 01 — PRD: Product Requirements Document — ChronoDB

## 1. Metadata and ownership
- Product: ChronoDB, a time-travel key-value store that **shows its own data structures while it works** (command-line)
- Course: Data Structures, FAST-NUCES Karachi, Section B
- Owners: Hamza Safdar (25k-0801), Shivam Kumar (25k-0580), M. Farhan Abid (25k-0799)
- Version: v2 draft (v1 + visual layer, power features and story demo) — Updated: [date] — Reviewed by: [names, date]

## 2. Executive summary
Normal key-value stores overwrite values, so past states are lost. ChronoDB keeps every version forever. A user can read any past version (by number, tag, or clock time), compare versions, undo and redo, see a key's full timeline, find who changed a key, and prove that history was never tampered with.

What makes ChronoDB different: **it makes its data structures visible.** It draws the persistent AVL tree in colour, showing which nodes are new and which are shared with older versions. It traces every insert and rotation step by step, exports a picture of two versions sharing nodes, plays the tree's history like a time-lapse, and keeps a live meter comparing its memory use with naive copying. The demo is a story, "Who changed the mark?", in which ChronoDB catches a secretly changed exam mark.

## 3. Problem statement
In a conventional key-value store an update destroys the old value. A user cannot audit a past state, undo a faulty update, find who changed a record and when, or prove that records were not altered. Copying the whole database on every change costs O(n) per update and does not scale. Persistent data structures solve this, but their main idea (structural sharing) is invisible, which makes them hard to learn and to explain.

## 4. Background and context
Git (snapshots, tags, branches, hash chains), Datomic (queries over past states), ZFS snapshots, SQL:2011 temporal tables (`AS OF` time queries), Clojure's persistent collections, and Merkle trees in Git and blockchains all use these ideas, but they are large and hard to study. ChronoDB is a small, fully self-implemented version built for teaching and explaining. See `PROPOSAL.md`.

## 5. Target users and use cases
- **Course evaluator / instructor**: watches the demo, asks "show me", questions the team in the viva.
- **Team member as operator / presenter**: types commands and narrates.
- **Demo personas (fictional)**: `clerk_ali` enters marks; `prof_khan` corrects a mark; `night_user` secretly changes a mark after the deadline.

Use cases: UC-1 store/update values · UC-2 read any past version (by number, tag, or time) · UC-3 compare versions · UC-4 undo/redo and roll back · UC-5 group edits atomically · UC-6 see a key's timeline · UC-7 find who changed a key · UC-8 **see** the tree, the sharing, and the algorithm steps · UC-9 prove history is untampered · UC-10 present the whole system as a guided story.

## 6. Goals and success metrics
| Goal | Metric | Target |
|---|---|---|
| G-1 Never lose history | Persistence test: old versions read identically after 100,000 later updates | 100% match |
| G-2 Cheap versions | New nodes per SET (TRACE / STATS) | ≤ about 1.44·log₂(n)+2 on average; report the measured number |
| G-3 Memory advantage | STATS meter + benchmark, 100,000 ops | Report both numbers and the ratio |
| G-4 Correctness | All AC pass in `ctest` | 100% |
| G-5 No leaks | Leak checker on tests + demo | 0 bytes leaked |
| G-6 Explainability | Instructor can see path copying, a rotation, the DIFF pointer-skip, and hashing collisions on screen | Each one shown in the story demo |
| G-7 Demo | Guided `DEMO` story | All main features in ≤ 6 minutes |
| G-8 Tamper evidence | `VERIFY` detects a forged version in the demo | Detected 100% in tests |

## 7. Functional requirements
Values are **strings** (D-01). Every successful change outside a transaction creates exactly one new version. Versions: v0 (empty), v1, v2, …

**Version references.** Wherever a command accepts a version, all of these work: `vN` or `@vN`, `@tagname`, `@"YYYY-MM-DD HH:MM"` (the latest version at or before that time), `@head`.

### 7.1 Core (Tier 1)
| ID | Requirement |
|---|---|
| FR-01 | `SET key value` stores the value in a new version (insert or update). |
| FR-02 | `GET key` returns the head value via the hash-table fast path. |
| FR-03 | `GET key @<version-ref>` returns the value as of that version. |
| FR-04 | `DEL key` marks the key deleted in a new version (tombstone); older versions still return the old value. |
| FR-05 | `RANGE lo hi [@ref]` lists live pairs with lo ≤ key ≤ hi in key order. |
| FR-06 | `DIFF refA refB` lists added (+), removed (−) and changed (~ old → new) keys in colour, followed by a stats line: nodes visited, total nodes, shared subtrees skipped. |
| FR-07 | `ROLLBACK ref` creates a new head version whose state equals that version. Nothing is erased. |
| FR-08 | `BEGIN`, several `SET`/`DEL`, then `COMMIT ["message"]` creates one version; `ABORT` discards everything. |
| FR-09 | `HISTORY key` prints every value the key has held as a coloured timeline with version, time and author (including deletions, rollbacks and undo/redo). |
| FR-10 | `BLAME key` prints who last changed the key, in which version, when, and with what message. |
| FR-11 | `AUTHOR name` sets the author for later versions (default `anonymous`). |
| FR-12 | `LOG` lists versions (number, tags, author, time, message). (The `--graph` option was removed in GUI-01; the GUI shows the timeline instead.) |
| FR-13 | `RUN file` runs commands from a file without pauses. `HELP [command]` shows the syntax. `EXIT` quits. |
| FR-14 | `STATS` shows the **memory meter**: versions, live keys, tree nodes allocated by path copying, nodes copy-everything would have allocated, the ratio, plus hash-table size, buckets, load factor and longest chain. |

### 7.2 Visual layer (makes the data structures visible)
| ID | Requirement |
|---|---|
| FR-15 | `TREE [@ref]` draws the AVL tree sideways in ASCII with key, height and balance factor. `TREE @ref --compare refA` colours nodes **green = not in refA (new)** and **grey = shared with refA** and prints the counts. Trees larger than 63 nodes are cut to the top levels with a "… (n more)" note. |
| FR-16 | `TRACE ON|OFF`. When on, each SET/DEL prints its steps: every comparison and direction, every node copied, every balance factor that breaks, which rotation (LL/RR/LR/RL) and how many nodes it created, and a final line "vN created: X new nodes, Y shared, height H". |
| FR-17 | `EXPORT refA [refB] file.dot|file.html` writes a picture. `.dot` is a Graphviz graph showing both roots and the shared nodes once (a DAG). `.html` is a self-contained page that draws the same picture with inline SVG (no internet, no libraries). |
| FR-18 | `PLAY refA refB [delay_ms]` redraws the tree for each version from A to B, like a time-lapse (default 700 ms per frame). |
| FR-19 | `HASHVIZ` draws the hash table: one row per non-empty bucket with its chain, plus a histogram of chain lengths. Very large tables show a summary and the 10 longest chains. |

### 7.3 Power features (each adds one more DSA idea)
| ID | Requirement |
|---|---|
| FR-20 | **Time travel by clock.** `GET key @"2026-11-20 22:00"` and any `@"time"` reference resolve to the latest version at or before that time (binary search). `CLOCK "YYYY-MM-DD HH:MM"` fixes a simulated clock (for demos/tests); `CLOCK REAL` returns to the system clock. Each change advances a simulated clock by 1 minute. |
| FR-21 | **Tags.** `TAG ref name` names a version; `TAGS` lists tags; `@name` works anywhere. Tag names are unique; re-tagging needs `TAG ref name --force`. |
| FR-22 | **Undo/redo.** `UNDO` returns the database to the state before the last change; `REDO` re-applies it. Both create a new version (history is never erased). Any new change clears the redo history. |
| FR-23 | **Prefix search.** `KEYS prefix*` lists live keys that start with the prefix, in order (e.g. `KEYS 25k-08*`). `KEYS` alone lists all keys. |
| FR-24 | **Did you mean.** An unknown command prints the closest valid command if it is within 2 edits (e.g. `HISTRY` → "did you mean HISTORY?"). |
| FR-25 | **Tamper-evident history.** Every node stores a hash of its subtree (Merkle hash). At commit each version is **sealed**: seal = hash(previous seal, root hash, author, message, time). `VERIFY [ref|ALL]` recomputes and reports `✔ intact` or `✖ version vN forged`, naming the first broken version. |
| FR-26 | **Demo-only forgery.** `TAMPER key value @ref` (only in builds with `CHRONODB_DEMO_TOOLS=ON`) replaces that version's root with a forged tree without re-sealing, to show VERIFY catching it. |
| FR-27 | **Polished CLI.** ASCII-art banner on start; smart prompt `chronodb[v12 · tag:final · tx 3 staged]>`; colours (green added, red deleted, yellow changed, grey shared, cyan info); `COLOR ON|OFF`; friendly errors (`✖ ... Try LOG.`). |
| FR-28 | **Guided story demo.** `DEMO [file]` runs `demo/story.txt`: lines starting `#SAY` print narration, `#PAUSE` waits for Enter, `#SCENE` prints a scene title; all other lines run as commands and are echoed. |

## 8. Non-functional requirements
| ID | Requirement |
|---|---|
| NFR-01 | All core structures and algorithms are written by the team: dynamic array, stack, persistent AVL, pointer set, hash table, version table, change log, transaction manager, diff, Merkle hashing and seals, undo/redo, binary search, edit distance, tree printing and layout. No `std::map/unordered_map/list/stack/queue/priority_queue/set/vector` in them. |
| NFR-02 | Every complexity in TRD §6 is checked against the code before the report. |
| NFR-03 | No memory leaks. |
| NFR-04 | C++17, standard library only, builds with one command on macOS, Windows and Linux. Graphviz is optional and only used to view `.dot` files. |
| NFR-05 | 100,000+ operations without crashing; the benchmark reports time and memory. |
| NFR-06 | Invalid input never crashes the program; errors start with `✖` (or `ERR` when colour is off). |
| NFR-07 | Keys up to 10,000 characters work. |
| NFR-08 | The visual commands never change the database (read-only). TRACE adds output only, never extra nodes. |
| NFR-09 | With `COLOR OFF` the output is plain text, so tests compare text exactly. |

## 9. Scope and exclusions
In scope: §7.1–7.3, the CLI (kept as a fully working backup), the desktop GUI (§18), tests, benchmark, story demo, report. Branches (old FR-29) were removed in GUI-01.
**Removed from earlier drafts:** real persistent deletion (Plan B). Tombstones are kept, and the report explains real deletion as a future improvement. Saving to disk is also removed; EXPORT covers "take something away from the program".
Out of scope: networking, multiple users at once, nested transactions, a GUI toolkit, garbage collection of old versions.

## 10. User journey — the story demo ("Who changed the mark?")
Full script with narration: `docs/08_Demo_Story.md`. Scenes:
1. **The class** — `clerk_ali` enters 8 marks; `TREE` shows the tree growing; `TAG v8 marks-entered`.
2. **Under the hood** — `TRACE ON`, one SET shows the path copy and a rotation; `TREE --compare` shows 4 new nodes and 4 shared.
3. **The correction** — `prof_khan` corrects a mark inside a transaction; another transaction is aborted and the head is unchanged.
4. **The incident** — the clock moves to 23:47; `night_user` changes a mark from 66 to 96 with the message "fix typo".
5. **The investigation** — `DIFF @marks-entered @head`, `HISTORY`, `BLAME`, and `GET ... @"2026-11-20 18:00"`.
6. **The proof** — `VERIFY ALL` ✔; `TAMPER` forges an old version; `VERIFY ALL` ✖ names it.
7. **The fix** — `UNDO` or `ROLLBACK @marks-entered`; `TREE --compare` shows the rollback created 0 nodes (O(1)); `REDO`/`UNDO` shown.
8. **The numbers** — `STATS` memory meter, `HASHVIZ`, `PLAY v1 v8`, `EXPORT v8 v9 sharing.html` opened in the browser.

## 11. UI/UX
- Prompt: `chronodb[v12 · tag:final]>`; during a transaction `chronodb[v12 · tx 3 staged]>`.
- Colours: green `+` added / new nodes; red `−` deleted; yellow `~` changed; grey shared nodes; cyan headings and info; bold for version numbers. `COLOR OFF` gives plain text.
- Symbols: `✔` success, `✖` error, `→` trace step. (Plain `OK`/`ERR`/`->` when colour is off, for Windows consoles without Unicode.)
- Every command has `HELP <command>` with syntax and one example.
- TREE format (sideways: the right subtree is printed above, the left below):
```
            ┌── 25k-0801 (h1, bf 0)
    25k-0799 (h2, bf -1)
            └── ...
```

## 12. Dependencies, assumptions, constraints
- Constraint: C++17 and the standard library only (`<thread>` for PLAY delays, `<chrono>`, `<ctime>`, `<iomanip>`, streams).
- Assumption (confirm with the instructor): `std::string` is allowed; `std::vector` is avoided in core code (D-07).
- Assumption: the terminal supports ANSI colours (macOS Terminal, VS Code terminal and Windows Terminal all do); `COLOR OFF` exists for any that don't.
- Optional: Graphviz (`brew install graphviz`) to render `.dot` files. The `.html` export needs nothing.

## 13. Security, privacy, and compliance
All demo data is fictional. The repo stays private until grading. `TAMPER` exists only in demo builds and is documented as a deliberate demo backdoor.

## 14. Edge cases and failure scenarios
| Situation | Expected result |
|---|---|
| A version, tag or time that does not exist | `✖ version v99 does not exist (head is v12). Try LOG.` / `✖ no tag 'x'. Try TAGS.` / `✖ no version at or before <time> (v1 is <time>)` |
| GET a missing or deleted key | `(nil)` |
| DEL a missing key | `✖ key not found`, no new version |
| SET a key to its current value | A new version is still created (D-08) |
| RANGE with lo > hi | Empty result |
| DIFF vN vN | `no differences` + stats (1 subtree skipped) |
| ROLLBACK v0 | New head version with an empty database |
| COMMIT / ABORT without BEGIN | `✖ no open transaction` |
| BEGIN inside a transaction | `✖ nested transactions are not supported` |
| COMMIT with nothing staged | `nothing to commit`, no version |
| ROLLBACK / UNDO / REDO / TAG / CHECKOUT inside a transaction | `✖ finish the transaction first` |
| UNDO with nothing to undo / REDO with nothing to redo | `✖ nothing to undo` / `✖ nothing to redo` |
| TAG with a name already used | `✖ tag exists (use --force)` |
| TREE on an empty version | `(empty tree)` |
| EXPORT to a path that cannot be written | `✖ cannot write file` |
| PLAY with A > B | Plays backwards |
| KEYS with an empty prefix `*` | All live keys |
| Unknown command within 2 edits of a real one | `✖ unknown command 'HISTRY' — did you mean HISTORY?` |
| Unknown command, nothing close | `✖ unknown command. Type HELP.` |
| VERIFY on a clean store | `✔ all N versions intact` |
| TAMPER in a non-demo build | `✖ TAMPER is only available in demo builds` |
| Very long key (10,000 chars) | Works; TREE shortens it to 20 chars + `…` |

## 15. Acceptance criteria
| AC | For | Check |
|---|---|---|
| AC-01 | FR-01/02 | `SET a 1` → `GET a` = 1; `SET a 2` → `GET a` = 2. |
| AC-02 | FR-03 | v1 `a=1`, v2 `a=2`: `GET a @v1` = 1, `@v2` = 2, `@v0` = (nil). |
| AC-03 | G-1 | Persistence test: snapshot a sample of versions, apply 100,000 more random SET/DEL, all snapshots still read identically **and** `VERIFY ALL` passes. |
| AC-04 | FR-04 | DEL hides the key at head, old versions keep it, re-adding works. |
| AC-05 | FR-05 | RANGE is sorted, inclusive, skips tombstones; lo > hi gives empty. |
| AC-06 | FR-06 | DIFF lists exactly the right changes, including between versions whose shapes differ after rotations and after ROLLBACK; `DIFF vN vN` → none; stats are reported. |
| AC-07 | FR-07 | ROLLBACK creates a new version equal to the target, allocates 0 new nodes, and later versions stay readable. |
| AC-08 | FR-08 | COMMIT of 3 ops gives exactly 1 version; ABORT leaves the head number, tree, hash table, undo stack and node counter of reachable nodes unchanged. |
| AC-09 | FR-09 | HISTORY is in version order and includes deletions, rollbacks and undo/redo. |
| AC-10 | FR-10 | BLAME gives the version, author, time and message of the last change. |
| AC-11 | FR-02 | The hash-table GET equals the tree GET at head after every command in a random run of 100,000 commands (including ROLLBACK/UNDO/REDO). |
| AC-12 | NFR-03 | Leak checker: 0 bytes leaked on tests and on the demo. |
| AC-13 | NFR-06 | Every row of §14 gives the stated result and the program keeps running. |
| AC-14 | FR-28 | `DEMO` runs `demo/story.txt` end to end; rehearsed in ≤ 6 minutes. |
| AC-15 | FR-15 | TREE output for a fixed 7-key insert sequence matches a stored expected text (COLOR OFF); `--compare` counts equal the counts reported by TRACE. |
| AC-16 | FR-16, NFR-08 | Inserting 1,2,3 shows an RR rotation; 3,1,2 shows LR; the node count with TRACE ON equals the count with TRACE OFF. |
| AC-17 | FR-17 | The exported `.dot` has exactly (unique nodes in A ∪ B) node lines and 2 root lines; shared nodes appear once. The `.html` file opens offline. |
| AC-18 | FR-18 | `PLAY` shows B−A+1 frames, and the database is unchanged afterwards. |
| AC-19 | FR-19 | HASHVIZ chain lengths add up to the key count; longest chain matches STATS. |
| AC-20 | FR-20 | With CLOCK fixed, `@"time"` returns the latest version at or before that time, for a time before v1 (error), an exact match, between two versions, and after head. |
| AC-21 | FR-21 | A tag resolves in GET/DIFF/ROLLBACK/TREE; a duplicate tag is rejected without `--force`. |
| AC-22 | FR-22 | SET×3, UNDO×2 → state of v1; REDO → state of v2; a new SET clears the redo history; each UNDO/REDO adds exactly one version. |
| AC-23 | FR-23 | `KEYS 25k-08*` returns exactly the matching live keys, in order. |
| AC-24 | FR-24 | `HISTRY` → HISTORY, `DIF` → DIFF, `XYZZY` → no suggestion. |
| AC-25 | FR-25/26 | VERIFY ALL ✔ on a clean store; after TAMPER of vK, VERIFY reports vK as the first broken version; the seals of earlier versions are unaffected. |
| AC-26 | FR-14 | STATS ratio = (Σ live keys over all versions) ÷ (nodes allocated), checked against a hand-computed small case. |

## 16. Risks and open questions
- R-1 Rotations during path copying (mutating a shared node corrupts history). Mitigation: AC-03 written first; `const` node fields.
- R-2 DIFF misalignment after rotations. Mitigation: key-order walk with explicit stacks.
- R-3 Feature creep: the core must be finished before the visual layer. Mitigation: plan gate M3 → M4.
- R-4 Unicode box characters look broken in some Windows consoles. Mitigation: `COLOR OFF` uses plain ASCII.
- R-5 The hash table drifts from head after ROLLBACK/UNDO. Mitigation: AC-11.
- Q-1 Is `std::vector` allowed? (ask the instructor) · Q-2 D-05 · Q-3 D-06 read-your-writes.

## 17. Review history and approvals
| Date | Reviewer(s) | Decision | Notes |
|---|---|---|---|
| [date] | Hamza, Shivam, Farhan | [agreed / changes requested] | v2: visual layer + power features added; Plan B delete and save-to-disk removed |

## 18. Graphical user interface (added in GUI-01)
A desktop GUI (`chronodb_gui`, Dear ImGui + GLFW + OpenGL) sits on top of the same `ChronoDB` facade; the console `chronodb` stays as a working backup.
- **One scrolling page, no sidebar.** A sticky frosted-glass top bar (brand, round navigation buttons, live stats with count-up, search with did-you-mean, undo/redo, author picker).
- **Overview (first screen):** big CHRONODB wordmark with the floating head tree and a version scrubber; dark "selected key" card on the left; dark version list with Restore on the right; toolbar (add key, sample class, 1,000 random keys, edit, group changes = transaction); bottom row (tree view, memory saved, undo, hash-table bars, integrity).
- **Sections below:** Time Travel (viewing a version, jump to a time with the binary-search steps, what changed, key timeline), Under the Hood (persistent AVL tree, try-an-insert step player on a sandbox, memory), Integrity (seal chain scan, verify, forge v3 in demo builds), Guided Demo (the 8-scene story, run for real on a separate database).
- **Look:** frosted glass in black, white and grey only; cards slide and fade in while scrolling. Exact values: `gui/design/DESIGN_SPEC.md`; visual source of truth: `gui/design/prototype/index.html` and `gui/design/screens/`.
- **Rule:** the GUI only calls the facade (plus `pavl::insert` on its own sandbox pool for the insert preview); it never changes a core structure.

## 19. Console menu (added in CON-01..05)
The console program `chronodb` now opens a **menu app** for people who have never used a command-line database. It mirrors the GUI: view all data, add or change a value (guided student marks or free key/value), delete, search with did-you-mean, time travel by version or clock time, compare versions, history and blame, undo / redo / restore, group changes (one transaction), under the hood (tree, copied nodes, step-by-step insert, hash table, memory saved), verify history. Admin extras: switch author, tags, import a command file, export an HTML picture, expert command line, plain-text mode. Help is three short pages, also opened by typing `?` at any question.
Every answer is validated (a clear reason, then the question again), destructive actions are confirmed, and each result is one plain-English line plus a one-line tip in data-structure terms.
`chronodb --commands` keeps the original command line (FR-01..FR-28 commands). The `DEMO` command was removed from the console; the guided story lives in the GUI (Guided Demo and "Watch the demo").
