# 02 — TRD: Technical Requirements Document — ChronoDB

The PRD says WHAT and WHY. This document says HOW. Requirement IDs (FR/NFR/AC) refer to `01_PRD.md`.
Anything marked **OPEN** is a decision the team must make (with the mentor's help) and record in §11 before coding that part.
Signatures in §5 are a **draft contract**: the team reviews them with the mentor, edits them, then freezes them (TRD gate).

## 1. Purpose and scope
In scope: data structures, module boundaries, interfaces, complexity targets, memory ownership, error handling, build, and validation for a single-process C++17 CLI.
Out of scope: changing product behaviour (go back to the PRD for that).

## 2. Architecture

```
            stdin / demo file
                   |
            +--------------+
            | CommandParser|   tokenises a line, validates arguments, prints results
            +------+-------+
                   | calls
            +------v-------+
            |   ChronoDB   |   facade: one method per command, owns everything below
            +--+--+--+--+--+
     +---------+  |  |  +-------------------+
     |            |  |                      |
+----v-----+ +----v--v------+  +------------v--+  +-------------+
|Transaction| | VersionTable |  |  HashTable    |  |  ChangeLog   |
| Manager   | | v0..vH:      |  | head key->val |  | key -> events|
| (Stack of | | root,author, |  | (fast GET)    |  | (HISTORY,    |
|  staged   | | msg, time    |  +---------------+  |  BLAME)      |
|  ops)     | +------+-------+                     +-------------+
+-----+-----+        | roots
      |       +------v--------------------------+
      +------>|  PersistentAVL (pure functions) |----> Diff (two-tree walk)
              |  insert / remove / get / range  |
              +------+--------------------------+
                     | allocates immutable nodes
              +------v------+
              |  NodePool   |  owns every AVLNode, frees all in destructor (D-03)
              +-------------+
Shared utilities: DynamicArray<T>, Stack<T> (our own)
```

Synchronous, single-threaded. No module except `CommandParser`/`main` touches `std::cin`/`std::cout`.

## 3. Technology decisions
| Area | Choice | Why |
|---|---|---|
| Language | C++17 | Course language; `std::string`, `std::chrono`, structured bindings |
| Build | CMake ≥ 3.16 + Ninja (or VS generator) | One command on Windows/macOS/Linux; VS Code CMake Tools integration |
| Compiler | g++ ≥ 9 (MinGW-w64 UCRT64 on Windows) or Apple clang / MSVC 2019+ | Free, standard |
| Tests | Own `TestFramework.h` (CHECK macros) + CTest | No third-party libraries (NFR-04) |
| Leak check | Windows: Dr. Memory; macOS: `leaks --atExit`; Linux/WSL: Valgrind or `-fsanitize=address` | NFR-03 |
| External libraries | **None** | Course constraint |

## 4. Repository layout
```
final dsa project/                (git repo "chronodb")
├─ CLAUDE.md                      mentor rules (auto-loaded by Claude Code)
├─ README.md                      build/run instructions, member-module table
├─ CMakeLists.txt
├─ .gitignore                     build/, *.exe, .DS_Store (.vscode/settings.json IS committed: no personal paths)
├─ .vscode/                       settings.json, launch.json, extensions.json (shared)
├─ docs/                          00..07, PROPOSAL.md, MENTOR_BRIEF.md
├─ include/chronodb/
│   ├─ DynamicArray.h             template, header-only
│   ├─ Stack.h                    template, header-only
│   ├─ AVLNode.h
│   ├─ NodePool.h
│   ├─ PersistentAVL.h
│   ├─ Diff.h
│   ├─ VersionTable.h
│   ├─ HashTable.h
│   ├─ ChangeLog.h
│   ├─ TransactionManager.h
│   ├─ ChronoDB.h
│   └─ CommandParser.h
├─ src/                           one .cpp per header above (except templates) + main.cpp
├─ tests/
│   ├─ TestFramework.h
│   ├─ test_main.cpp
│   └─ test_dynamic_array.cpp, test_stack.cpp, test_avl.cpp, test_persistence.cpp,
│      test_hash_table.cpp, test_version_table.cpp, test_transactions.cpp,
│      test_range.cpp, test_diff.cpp, test_history_blame.cpp, test_cli.cpp
├─ bench/benchmark.cpp
├─ demo/student_marks.txt
└─ report/REPORT_OUTLINE.md
```

## 5. Components and interfaces (draft contract)

### 5.1 DynamicArray<T>, Stack<T>  (owner: see plan)
```cpp
template <typename T> class DynamicArray {
public:
    void push_back(const T& x);  T& operator[](size_t i);  const T& operator[](size_t i) const;
    size_t size() const;  bool empty() const;  void clear();
    // rule of three (or five): copy ctor, copy assignment, destructor
};
template <typename T> class Stack {
public:
    void push(const T& x);  void pop();  T& top();  bool empty() const;  size_t size() const;
};
```
Growth: double capacity when full (amortised O(1) push).

### 5.2 AVLNode and NodePool
```cpp
struct AVLNode {                 // immutable after construction
    const std::string key;
    const std::string value;
    const bool        deleted;   // tombstone flag (D-04 Plan A)
    const AVLNode* const left;
    const AVLNode* const right;
    const int         height;
};
class NodePool {                 // D-03: arena — owns every node
public:
    const AVLNode* make(const std::string& k, const std::string& v, bool deleted,
                        const AVLNode* l, const AVLNode* r);   // computes height
    size_t allocated() const;    // for STATS and the benchmark
    ~NodePool();                 // deletes every node it ever made
    // non-copyable
};
```
`const` members make "never mutate a node" a compile error, not a promise.

### 5.3 PersistentAVL (free functions; nothing here owns memory)
```cpp
struct KeyValue { std::string key, value; };   // added at T-00 (was used but never defined)
namespace pavl {
const AVLNode* insert(NodePool&, const AVLNode* root, const std::string& key, const std::string& val);
const AVLNode* markDeleted(NodePool&, const AVLNode* root, const std::string& key, bool& found); // Plan A
const AVLNode* removeReal(NodePool&, const AVLNode* root, const std::string& key, bool& found);  // Plan B, stretch
bool get(const AVLNode* root, const std::string& key, std::string& out);   // false if absent or tombstone
void range(const AVLNode* root, const std::string& lo, const std::string& hi,
           DynamicArray<KeyValue>& out);                                     // live keys only, sorted
int  height(const AVLNode* n);   int balanceFactor(const AVLNode* n);
}
```
Rule: insert returns a NEW root; the old root and every node reachable from it are unchanged. Rotations build new nodes.

### 5.4 VersionTable
```cpp
struct VersionInfo { const AVLNode* root; std::string author; std::string message; long long timestamp; };
class VersionTable {
public:
    VersionTable();                                   // creates v0: root = nullptr, author "system"
    int  commit(const AVLNode* root, const std::string& author, const std::string& msg); // returns new id
    bool exists(int v) const;
    const AVLNode* rootOf(int v) const;               // precondition exists(v)
    const VersionInfo& info(int v) const;
    int  head() const;                                // latest version id
};
```
ROLLBACK vN = `commit(rootOf(N), author, "rollback to vN")` — O(1) besides the hash-table update.

### 5.5 HashTable (head fast path) and ChangeLog
```cpp
class HashTable {                 // D-10: separate chaining, FNV-1a, max load 0.75, double + rehash
public:
    void put(const std::string& key, const std::string& val);
    bool get(const std::string& key, std::string& out) const;
    bool erase(const std::string& key);
    void clear();  size_t size() const;  double loadFactor() const;
};
struct ChangeEvent { int version; std::string value; bool deleted; };
class ChangeLog {                 // D-09 (OPEN): per-key list of events
public:
    void record(const std::string& key, int version, const std::string& value, bool deleted);
    void history(const std::string& key, DynamicArray<ChangeEvent>& out) const;   // oldest first
    bool last(const std::string& key, ChangeEvent& out) const;                     // for BLAME
};
```
Invariant **H-1**: after every completed command, for every key k, `HashTable.get(k)` equals `pavl::get(rootOf(head), k)`.

### 5.6 Diff
```cpp
struct Change { enum Kind { ADDED, REMOVED, CHANGED } kind; std::string key, oldValue, newValue; };
void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out);   // sorted by key
```
Approach: two in-order iterators driven by our own `Stack<const AVLNode*>`, merged by key like merging two sorted lists. When both iterators are about to descend into the **same pointer**, that whole subtree is identical, so both skip it. Tombstones count as "absent".
Honest complexity: O(n) worst case (e.g. after many rotations or after ROLLBACK to a distant version); much less when few keys changed and shapes still share subtrees. The report must say exactly this.

### 5.7 TransactionManager
```cpp
struct StagedOp { enum Kind { SET, DEL } kind; std::string key, value; };
class TransactionManager {
public:
    bool begin();                        // false if already open (no nesting, D-06)
    bool isOpen() const;
    void stage(const StagedOp& op);
    void takeAll(DynamicArray<StagedOp>& outInOrder);   // used by COMMIT; empties the stack
    void abort();                        // discards staged ops; touches nothing else
};
```
Note for the owner: a stack gives ops back in reverse (LIFO). Think about which order COMMIT must apply them in and why it matters for `SET a 1; SET a 2`.

### 5.8 ChronoDB facade and CommandParser
```cpp
struct Status { bool ok; std::string message; };
class ChronoDB {
public:
    Status set(const std::string& k, const std::string& v);
    Status del(const std::string& k);
    bool   get(const std::string& k, std::string& out) const;              // hash fast path
    Status getAt(const std::string& k, int version, std::string& out, bool& found) const;
    Status range(const std::string& lo, const std::string& hi, int version, DynamicArray<KeyValue>& out) const; // version -1 = head
    Status diff(int a, int b, DynamicArray<Change>& out) const;
    Status rollback(int v);
    Status begin();  Status commit(const std::string& msg);  Status abort();
    Status history(const std::string& k, DynamicArray<ChangeEvent>& out) const;
    Status blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const;
    void   setAuthor(const std::string& a);
    int    head() const;  size_t nodeCount() const;
    const VersionInfo& versionInfo(int v) const;   // added at T-00: needed by LOG (FR-12)
    size_t keyCount() const;                       // added at T-00: needed by STATS (FR-14)
};
class CommandParser { public: explicit CommandParser(ChronoDB&); bool execute(const std::string& line, std::ostream& out); // false on EXIT
                      std::string prompt() const; };   // added at T-00: "chronodb[vN]> " / "chronodb[vN*]> " (PRD §11)
```
CLI syntax: `SET k v`, `GET k [@vN]`, `DEL k`, `RANGE lo hi [@vN]`, `DIFF vA vB`, `ROLLBACK vN`, `BEGIN`, `COMMIT ["message"]`, `ABORT`, `HISTORY k`, `BLAME k`, `AUTHOR name`, `LOG`, `STATS`, `RUN file`, `HELP`, `EXIT`. Commands are case-insensitive; keys and values are case-sensitive; double quotes allow spaces in values/messages.

## 6. Complexity targets (verify against code before the report)
n = live keys, H = tree height ≤ 1.44·log₂(n+2), V = versions, k = results, c = changes for a key.
| Operation | Time | New space | Note |
|---|---|---|---|
| SET / DEL (tombstone) | O(log n) | O(log n) nodes | path copy + ≤ 2 rotations, each creates new nodes |
| GET head | O(1) avg, O(n) worst | 0 | worst case: all keys collide in one chain |
| GET @vN | O(log n) | 0 | +O(1) version lookup |
| RANGE | O(log n + k) | O(k) output | pruning both sides; tombstones visited but not output (Plan A cost) |
| DIFF | O(n) worst; ~O(d·log n) when d keys changed and subtrees still shared | O(H) stacks + output | do NOT claim "always proportional to changes" |
| ROLLBACK | O(1) for the version + cost of hash update (D-05) | O(1) | |
| COMMIT of m ops | O(m log n) | O(m log n) | |
| ABORT | O(m) | 0 | staged ops dropped |
| HISTORY | O(c) with change list; O(V log n) by scanning versions | | D-09 |
| BLAME | O(1) with change list (last event) | | |
| Copy-everything baseline | O(n) per update | O(n) per update | for the benchmark only |

Tombstone cost (Plan A): deleted keys stay in the tree, so n means "keys ever inserted", and searches/ranges walk past dead nodes.

## 7. Memory ownership (D-03)
Options the mentor must teach (MENTOR_BRIEF 3.2): reference counting, arena, mark-and-sweep pass.
Proposed: **arena (`NodePool`)**. Reasoning: history is never erased, so nearly every node stays reachable from some version until the program ends. Only aborted-transaction nodes and temporary copies become garbage; the arena frees them at exit. Cost: that garbage is not reclaimed during the run (bounded by work done). Ref-counting would reclaim it but costs a counter per node, updates on every share, and careful code on every path. Leak check proves "no leaks" at exit (AC-12).

## 8. Non-functional design
- Performance: 100,000 SETs must finish in seconds on a laptop (Release build). Benchmark measures time and node count.
- Robustness: every parser path validates argument count and version format (`@v12`, `v12`); nothing throws past `main`.
- Maintainability: one class per file, header doc comments with complexity, task IDs in commits.

## 9. Error handling
All user-facing errors are `Status{false, "ERR ..."}` produced by `ChronoDB`, printed by `CommandParser`. Exact messages are in PRD §14. Internal invariant violations use `assert` in Debug builds.

## 10. Validation strategy
Unit tests per module, integration tests through `ChronoDB`, end-to-end tests through `CommandParser` with string streams, randomised persistence test (AC-03), hash-consistency test (AC-11), leak check (AC-12), benchmark (G-2, G-3). Details in `05_Testing.md`.

## 11. Decision records
Format: Decision / Status / Context / Options / Choice and rationale / Trade-offs / Open questions.

| ID | Decision | Status | Choice (proposed) |
|---|---|---|---|
| D-01 | Value type | proposed | `std::string` (ints stored as text) |
| D-02 | Key ordering | proposed | `std::string` `<` (byte order) |
| D-03 | Node memory ownership | proposed | Arena `NodePool` (§7) |
| D-04 | Deletion | decided | Plan A tombstone now; Plan B real persistent delete is stretch |
| D-05 | Hash table update on ROLLBACK | **OPEN** | Options: rebuild from tree O(n), or apply DIFF(head, target) O(changes) typical / O(n) worst. Decide with mentor. |
| D-06 | Transactions | proposed | One COMMIT = one version; no nesting. **OPEN**: should GET inside a txn see staged values? |
| D-07 | `std::vector` inside core | proposed | Not used; own `DynamicArray` until instructor confirms |
| D-08 | SET to identical value | proposed | Still creates a version (honest audit log) |
| D-09 | HISTORY data | **OPEN** | Scan all versions O(V log n) vs per-key change list O(c). Recommended: change list. |
| D-10 | Hash collisions | proposed | Separate chaining, FNV-1a 64-bit, resize ×2 at load 0.75 |
| D-11 | Timestamps | proposed | `std::chrono::system_clock`, seconds since epoch, printed as local time |

Write the full record (all 7 fields) in this section when a decision changes from proposed/OPEN to decided.

## 12. Open questions
Q-1 `std::vector` permission (instructor). Q-2 D-05. Q-3 D-06 read-your-writes. Q-4 D-09.
