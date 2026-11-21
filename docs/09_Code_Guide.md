# 09 — Code Guide: where everything is

ChronoDB has three layers. The **core** is the data structures; it never prints. The **insight** helpers read the core and draw it. The **interface** is the console, the command line and the GUI. Every user action goes through one class, the `ChronoDB` facade.

```
 console menu (ConsoleApp) ─┐
 command line (CommandParser)┼──► ChronoDB facade ──► core data structures
 desktop GUI (gui/)  ────────┘         │
                                       └─► insight helpers (TreePrinter, HashViz, Exporter)
```

## Core data structures (`include/chronodb/` + `src/`)
| File | What it is |
|---|---|
| `DynamicArray.h` | Growable array (doubling); used instead of `std::vector` everywhere. |
| `Stack.h` | LIFO stack on top of DynamicArray (transactions, Diff, undo/redo). |
| `AVLNode.h`, `NodePool.*` | Immutable tree node (key, value, tombstone, children, height, bornIn, Merkle hash, size) and the arena that owns and frees every node (D-03). |
| `PersistentAVL.*` | Path-copying insert, tombstone delete, get, range, prefix: every change returns a new root. |
| `Merkle.*` | FNV-1a 64, node hashes and version seals. |
| `VersionTable.*` | Versions v0..vH: root, author, message, time, seal; binary search by time. |
| `Clock.*` | Real or simulated time; parse and format "YYYY-MM-DD HH:MM". |
| `HashTable.*` | Separate chaining, FNV-1a, x2 at load 0.75: the O(1) GET at head, and the tag table. |
| `ChangeLog.*` | Per-key event lists for HISTORY and BLAME. |
| `TransactionManager.*` | BEGIN / COMMIT / ABORT staging. |
| `UndoRedo.*` | Two stacks of version ids. |
| `Diff.*` | Two in-order walks that skip shared subtrees, with statistics. |
| `PointerSet.*` | Open-addressing set of node pointers (compare, export, verify). |

## Facade
| File | What it is |
|---|---|
| `ChronoDB.*` | One method per action; keeps the hash table equal to the head tree (H-1) and every version sealed. |

## Insight helpers (read-only)
| File | What it is |
|---|---|
| `TreePrinter.*` | Draws a tree sideways; `--compare` marks new vs shared nodes. |
| `HashViz.*` | Draws hash-table buckets and a chain-length histogram. |
| `Exporter.*` | Writes `.dot` and offline `.html` pictures of two versions. |
| `Stats.h`, `Trace.h` | STATS numbers; the TraceSink observer the core reports insert steps to. |

## Interface
| File | What it is |
|---|---|
| `main.cpp` | Starts the menu (`--plain`), or the command line (`--commands`). |
| `ConsoleUI.*` | Console toolkit: header, menu, ask / askNumber / askYesNo, pickFromList, paged table, ok / warn / err / tip. Streams in and out, so it is testable. |
| `ConsoleApp.*` | The menu app (below). |
| `CommandParser.*` | The original command line; also the engine for import, TRACE, expert mode, the GUI's demo and the tests. |
| `Ansi.h`, `Suggest.*` | Colour helper; edit distance for did-you-mean. |
| `gui/` | Desktop GUI (Dear ImGui): `App`, the five sections, `Tour` (Watch the demo), widgets, glass, motion. See `GUI_BUILD_SUMMARY.md`. |

## The console menu (`ConsoleApp`)
```
 1 View all data            table of key / value / last changed
 2 Add or change a value    student mark or any key; current value shown; confirm
 3 Delete a key             pick, confirm; older versions keep it
 4 Search                   prefix search, did-you-mean, then history / change / delete
 5 Time travel              by version or clock time (binary-search steps), restore
 6 Compare two versions     added / changed / removed + DIFF stats
 7 History of a key         timeline + blame
 8 Undo, redo or restore    O(1), 0 new nodes
 9 Group changes            staged changes saved as ONE version, or cancelled
10 Under the hood           tree, last change's copied nodes, TRACE of one insert, hash table, memory saved
11 Check history is safe    VERIFY ALL
12 Admin tools              author, tags, import file, HTML export, expert command line, plain mode
 H Help                     three pages; also '?' at any question
```

## Tests (`tests/`)
One file per structure or feature, all compiled into `chronodb_tests` and run by `ctest`. `test_console_app.cpp` drives the menu with scripted answers. See `docs/05_Testing.md` §2.
