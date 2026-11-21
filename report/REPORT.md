# ChronoDB — A Time-Travel Key-Value Store That Shows Its Own Data Structures

**Final report (draft for team review)** · Data Structures, Section B · FAST-NUCES Karachi

| Roll no. | Name |
|---|---|
| 25k-0801 | Hamza Safdar |
| 25k-0580 | Shivam Kumar |
| 25k-0799 | M. Farhan Abid |

> **Before submitting:** read §12 (who wrote what) and §14 (use of AI) and make sure every member agrees with them. Add the screenshots marked [screenshot]. Export this file to PDF.

---

## 1. Introduction and problem

In an ordinary key-value store an update destroys the old value, so nobody can audit a past state, undo a faulty update, or prove who changed a record. Copying the whole database on every change keeps history but costs O(n) time and memory per update.

ChronoDB never overwrites anything. Every change creates a new immutable version; every earlier version stays readable by number (`@v3`), by tag (`@marks-entered`) or by clock time (`@"2026-11-20 18:00"`). Versions share unchanged data through a **persistent AVL tree with path copying**, so a new version costs about log n new nodes instead of n. ChronoDB also makes these structures **visible** (TREE, TRACE, EXPORT, PLAY, HASHVIZ, STATS) and makes history **tamper-evident** with Merkle hashes and a seal chain (VERIFY).

## 2. Requirements summary

29 functional requirements in three groups (PRD §7):
- **Core:** SET / GET / DEL (tombstones), GET at any version, RANGE, DIFF with statistics, ROLLBACK, BEGIN / COMMIT / ABORT, HISTORY, BLAME, AUTHOR, LOG, RUN / HELP / EXIT, STATS.
- **Visual layer:** TREE and TREE --compare, TRACE, EXPORT (.dot / .html), PLAY, HASHVIZ.
- **Power features:** time queries + CLOCK, tags, UNDO / REDO, KEYS prefix search, did-you-mean, VERIFY + TAMPER, polished CLI, guided DEMO story. Branches (a stretch goal) were dropped from scope.

Removed from earlier drafts: real persistent deletion (we keep tombstones; see §13) and saving to disk.
Non-functional: all structures self-written, no `std::vector/map/list/...` in core code, C++17 only, no leaks, 100,000+ operations, invalid input never crashes.

## 3. Architecture

Three layers (TRD §2):

```
 INTERFACE   main (banner, REPL) · CommandParser (tokens, version refs, HELP) · Ansi (colours) · Suggest · Demo
     │
 FACADE      ChronoDB: one method per command; keeps H-1 (hash table == head tree) and S-1 (every version sealed)
     │
 INSIGHT     TreePrinter · Exporter · HashViz · Stats          (read-only; never create versions or nodes)
     │
 CORE        PersistentAVL · Diff · VersionTable · Clock · HashTable · ChangeLog · TransactionManager · UndoRedo
             NodePool (arena) · PointerSet · Merkle · DynamicArray<T> · Stack<T>
```

The core never prints. TRACE works through an observer (`TraceSink*`): when it is null nothing happens, and a test proves TRACE never changes the node count.

## 4. Data structures and why

| Structure | Used for | Why this choice | What another choice would cost |
|---|---|---|---|
| **Persistent AVL tree** (path copying, immutable `const` nodes) | every version's contents | Height ≤ 1.44·log₂(n+2), so each update copies ~log n nodes; old versions are untouched | Plain BST: sorted inserts give height n, so O(n) copies per update. Red-black: also balanced, but more cases; copy cost similar. Copy-everything: O(n) per update (§8: 2,289× more nodes at 100,000 ops) |
| **Tombstones** (`deleted` flag) | DEL | Same shape as before, no rebalancing; O(log n) | Real persistent delete needs successor swaps and rebalancing (left as an improvement); tombstones stay in the tree, so n counts all keys ever inserted |
| **NodePool arena** (D-03) | owning every node | Nodes are shared by many versions, so no node owns its children; one owner frees all nodes once | Reference counting: a counter in every `const` node, updates on every share; mark-and-sweep: extra pass and flags. History is never erased, so early freeing would recover almost nothing |
| **DynamicArray<T>** (doubling) | versions, results, node list | Amortised O(1) append, O(1) index | +1 growth: n²/2 copies, O(n) per append |
| **HashTable** (separate chaining, FNV-1a, ×2 at load 0.75) | O(1) GET at head; tag table | Simple, robust under high load | Worst case O(n) if every key collides |
| **PointerSet** (open addressing, linear probing) | TREE --compare, EXPORT, VERIFY ALL | No allocation per entry, cache friendly; we never delete, so no tombstone slots | Chaining would allocate a link per pointer |
| **VersionTable** + binary search by time | versions, metadata, seals, `@"time"` | Version = array index → O(1) lookup; times never decrease → O(log V) search | Linear scan: O(V) |
| **Stack<T>** | transactions, Diff's two walks, undo/redo | LIFO is exactly what these need; built on DynamicArray | Linked nodes: one allocation per push |
| **ChangeLog** (per-key event lists) | HISTORY O(c), BLAME O(1) | Answer from the key's own list | Scan every version: O(V log n) |
| **Merkle hashes + seal chain** (FNV-1a 64) | VERIFY | Node hash covers key, value, flag and children's hashes; seal(v) = H(seal(v−1), root hash, author, message, time) | Hashing whole versions: O(n) per version and no sharing |
| **Edit distance DP** (two rows) | did-you-mean | O(|a|·|b|) time, O(|b|) space | Full table: O(|a|·|b|) space |

## 5. Memory ownership (D-03)

Every node is created by `NodePool::make` and deleted exactly once in `~NodePool`. Nodes never delete each other, and `NodePool` cannot be copied, so double frees are impossible. Garbage (temporary copies replaced during rotations, TAMPER's forged nodes) is freed at exit. Trade-off: memory only grows during a run, which is acceptable because history is never deleted.

**Leak evidence** (`report/leak_check.txt`, macOS `leaks --atExit`): test binary **0 leaks for 0 total leaked bytes**; full story demo **0 leaks**; AddressSanitizer + UBSan build: all tests pass with no reports.

## 6. Complexity (every row re-checked against the code)

n = keys in the tree (incl. tombstones), V = versions, k = results, d = differing keys, c = changes to one key, U = unique nodes over all versions, L = key length.

| Operation | Time | New nodes | Checked in code / tests |
|---|---|---|---|
| SET / DEL | O(log n) (×L for string compares) | O(log n) | `pavl::insert`, `markDeleted`; measured 16.1 new nodes per SET at 100,000 ops (bound 1.44·log₂n+2 ≈ 25) |
| GET head | O(1) average, **O(n) worst** | 0 | `HashTable::get`; worst case when all keys share one chain |
| GET @vN / @tag / @"time" | O(log n) / +O(1) avg / +**O(log V)** | 0 | `VersionTable::atOrBefore` is a binary search |
| RANGE / KEYS prefix | O(log n + k) (+ tombstones in range) | 0 | pruned walks in `rangeRec`, `prefixRec` |
| DIFF | **O(n) worst**; ~O(d log n) when subtrees are shared | 0 | `diff` skips equal pointers; test: one change in a 10,000-key tree visits < 100 of 20,000 nodes; DIFF prints the real counts |
| ROLLBACK / UNDO / REDO | O(1) for the version + O(d log n) hash/ChangeLog update (D-05), O(n) worst | **0** | `moveHeadTo` reuses the target root; tests check the node counter does not move |
| COMMIT of m ops / ABORT | O(m log n) / O(m) | O(m log n) / 0 | staging never builds nodes (test `abort_untouched`) |
| HISTORY / BLAME | O(c) / O(1) average | 0 | `ChangeLog` |
| TREE | O(n), printing capped at 63 nodes | 0 | `TreePrinter` |
| TREE --compare / EXPORT | O(n_A + n_B) expected | 0 (PointerSet O(n_A)) | shared subtrees counted in O(1) via `AVLNode::size` |
| VERIFY ALL | **O(V + U)** | 0 | each unique node re-hashed once (PointerSet) + seal chain |
| HASHVIZ | O(buckets + n) | 0 | |
| STATS | O(buckets) | 0 | counters are O(1); the longest-chain figure scans the buckets (the TRD said O(1); corrected here) |
| did-you-mean | O(C·L²) | | two-row DP |

**Honest notes.** DIFF is *not* always proportional to the number of changes: after a far rollback it is O(n), and its stats line shows it. FNV-1a is *not* cryptographic: VERIFY is **tamper-evident** (catches accidental or naive changes), **not secure** against a determined attacker.

## 7. Seeing it work

[screenshot] `TREE @v9 --compare v8` from the story: 4 new nodes (green), 5 shared (grey).
[screenshot] `TRACE ON` + one SET: the path, the copies, "balance factor at 25k-0580:DS = +2", "LL rotation (2 new nodes)".
[screenshot] `exports/sharing.html`: v8 and v9 drawn together, shared nodes stored once.
[screenshot] `HASHVIZ` and `STATS`.

### Console menu
The console program opens a numbered menu that mirrors the GUI (view, add or change, delete, search, time travel, compare, history, undo / redo / restore, group changes, under the hood, verify, admin tools). Each result is one plain-English line plus a tip in data-structure terms; `chronodb --commands` keeps the original command line.

### User interface (GUI)
Besides the console (kept as a working backup), ChronoDB has a desktop GUI built with Dear ImGui, GLFW and OpenGL: one scrolling page with a sticky frosted-glass top bar (live counters, search with did-you-mean, undo/redo, author). The **Overview** shows the selected key, the CHRONODB wordmark above the floating head tree (nodes new in the shown version are filled) and a version scrubber; **Time Travel** shows any version, finds the version at a clock time by binary search (and shows the probed versions), and diffs two versions; **Under the Hood** replays an insert step by step on a sandbox copy (path copies, the imbalance, the rotation) without touching the database; **Integrity** scans the seal chain and catches a forged version; **Guided Demo** runs the "Who changed the mark?" story scene by scene on its own database. The GUI only calls the `ChronoDB` facade; the only additions to the core API were two read-only accessors (`canUndo()`, `canRedo()`). Screenshots: `report/screens/01_overview.png` … `06_empty_start.png`.

## 8. Benchmark

Method: `bench/benchmark.cpp`, Release build (`-DCHRONODB_DEMO_TOOLS=OFF`), Apple M5, fixed seed 20261120, random keys from a key space equal to the number of operations (about 63% inserts, 37% updates). Path copying is timed. Copy-everything is counted with the STATS formula (sum of live keys over all versions); for n = 1,000 the tree was also **really copied** after every operation, and the measured count equals the formula exactly.

| SETs | Path copying time | Path copying nodes | Nodes per SET | Copy-everything nodes | Ratio |
|---|---|---|---|---|---|
| 1,000 | 0.4 ms | 9,356 | 9.36 | 368,674 (measured: 368,674 in 11.3 ms) | 39× |
| 10,000 | 4.5 ms | 127,919 | 12.79 | 36,962,978 | 289× |
| 100,000 | 75.2 ms | 1,610,239 | 16.10 | 3,685,137,268 | **2,289×** |

Nodes per SET grow like log n (9.4 → 12.8 → 16.1), while copy-everything grows like n per SET, so the gap widens with size. In the small story demo the ratio is only 1.8× (STATS), which is why the large-scale numbers matter. (`sizeof(AVLNode)` = 96 bytes plus string storage, so 3.7 billion copied nodes would be several hundred GB; path copying needs about 150 MB.)

## 9. Testing

Own framework (`tests/TestFramework.h`: TEST / CHECK / CHECK_EQ / SKIP) run by CTest. **179 tests pass, 0 fail, 1 skipped** (the stretch branches test).
- **Unit:** every structure (DynamicArray, Stack, Merkle vectors, NodePool, AVL rotations and invariants, tombstones, Diff, HashTable, PointerSet, VersionTable, Clock, ChangeLog, TransactionManager, UndoRedo).
- **Integration** through `ChronoDB`: transactions, rollback, undo/redo, tags, VERIFY/TAMPER, STATS.
- **End-to-end golden text** through `CommandParser` with COLOR OFF and a fixed clock: every PRD §14 error row, TREE, TRACE (RR and LR rotations), HASHVIZ, STATS.
- **Randomised:** Diff vs a brute-force reference on 300 version pairs; **AC-11** 100,000 random commands (SET/DEL/ROLLBACK/UNDO/REDO/transactions), hash table == head tree throughout; **AC-03** old versions unchanged after 100,000 further commands, then VERIFY ALL intact.
- **Demo smoke test (AC-14):** the whole story runs with exactly the two planned errors.
- **Memory:** leak check and sanitizers (§5).

All 27 acceptance criteria are covered by tests except AC-27 (branches, stretch, not built) and AC-12/AC-14, which are checked by the leak report and the timed rehearsal.

## 10. Demo: "Who changed the mark?"

`DEMO` runs `demo/story.txt` (about 6 minutes, fictional data): (1) clerk_ali enters 8 marks and tags v8; (2) TRACE shows one SET copying 4 nodes with an LL rotation, TREE --compare shows 4 new / 5 shared; (3) prof_khan corrects a mark in a transaction, and an aborted transaction leaves no trace; (4) at 23:47 night_user changes 66 → 96 with the message "fix typo"; (5) DIFF, HISTORY, BLAME and a time query at 18:00 expose it; (6) VERIFY ALL passes, TAMPER forges v3, VERIFY names v3; (7) UNDO/REDO/UNDO, and TREE --compare shows the undo created 0 nodes; (8) STATS, HASHVIZ, PLAY, EXPORT, and a typo answered with "did you mean HISTORY?".

## 11. Design decisions

Full 7-field records in TRD §11. Key ones: D-03 arena; D-04 tombstones only; **D-05** ROLLBACK/UNDO/REDO/COMMIT update the hash table and ChangeLog by applying Diff(old head, new head); **D-06** GET reads the committed head, COMMIT is all-or-nothing, no nesting; D-08 SET to the same value still creates a version; D-12 FNV-1a Merkle hashing; D-13 "latest version at or before t"; D-15 undo/redo as two stacks, each creating a new version; D-17 TAMPER only in demo builds.

## 12. Member-to-module table (must match the git history)

The plan (docs/03 §2) assigned the modules below. **The git history shows that all implementation commits from T-01 onwards were made from M. Farhan Abid's account with Claude Code as co-author**, because Hamza and Shivam were unavailable at the time. Update this table to describe what each member actually did (review, testing, demo, report), honestly.

| Member | Planned modules | Actual contribution (fill in) |
|---|---|---|
| Hamza Safdar | NodePool, persistent AVL, RANGE/KEYS, PointerSet, TREE, TRACE, EXPORT, PLAY, benchmark | |
| Shivam Kumar | DynamicArray, Merkle, VersionTable + Clock, HashTable, rollback, ChangeLog, HASHVIZ, time query, tags, VERIFY | |
| M. Farhan Abid | Stack, Diff, transactions, facade + CLI, STATS, coloured DIFF + LOG --graph, UNDO/REDO, did-you-mean, story | Project setup, task management, directed the AI-assisted implementation of all modules (see §14) |

## 13. Limitations and improvements

- **Real persistent deletion** (in-order successor + rebalancing) instead of tombstones, so dead keys stop costing search time.
- **Saving to disk** and reloading.
- **Reclaiming garbage nodes** during a run (rotation leftovers) with mark-and-sweep.
- **Cryptographic hashing** (SHA-256) for real security; FNV-1a is only tamper-evident.
- STATS' longest-chain figure could be kept up to date to make STATS truly O(1).
- A graphical interface; the HTML export draws at most 400 nodes.

## 14. References and use of AI

- Driscoll, J. R., Sarnak, N., Sleator, D. D., Tarjan, R. E. (1989). *Making Data Structures Persistent*. Journal of Computer and System Sciences 38(1).
- Merkle, R. C. (1987). *A Digital Signature Based on a Conventional Encryption Function*. CRYPTO '87.
- Course textbook; AI Engineering Handbook (The Study Room), AI-DLC.

**Use of AI (Claude Code, Anthropic).** Claude Code was first used as a mentor and for non-core scaffolding (build files, headers, CLI shell, test framework). From task T-01 onwards, at the team's request while two members were unavailable, **Claude Code wrote the implementations and tests of the data structures and features**, with every commit marked `Co-Authored-By: Claude`. **The desktop GUI (GUI-01..GUI-08) was also generated by Claude Code**, from the team's design pack (prototype, screens and spec), on the branch `gui-build`; each phase names the planned driver (Hamza, Shivam or Farhan), who must review that part and be able to explain it. The team directed the work, ran and checked every build and test, and is responsible for understanding and explaining each module. *(Team: confirm this paragraph matches what your instructor allows, and describe your own review work.)*
