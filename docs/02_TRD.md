# 02 — TRD: Technical Requirements Document — ChronoDB (v2)

The PRD says WHAT and WHY; this document says HOW. IDs (FR/NFR/AC) refer to `01_PRD.md`.
Anything marked **OPEN** is decided by the team (with the mentor) and recorded in §11 before that part is coded.
Signatures in §5 are a **draft contract**: review them with the mentor, edit, then freeze them (TRD gate).

## 1. Purpose and scope
Data structures, module boundaries, interfaces, complexity targets, memory ownership, error handling, build, and validation for a single-process C++17 CLI. Product behaviour changes go back to the PRD.

## 2. Architecture
Three layers. The **core** is pure data structures and never prints. The **insight layer** reads the core (and receives trace events) and turns it into pictures and numbers. The **interface layer** owns all input/output.

```
 ┌───────────────────────────── INTERFACE LAYER ─────────────────────────────┐
 │  main.cpp (banner, REPL)   CommandParser (tokens, version refs, HELP)      │
 │  Suggest (edit distance)   Ansi (colours on/off)   Demo (story runner)     │
 └───────────────┬───────────────────────────────────────────────────────────┘
                 │ calls
 ┌───────────────▼───────────── ChronoDB facade ─────────────────────────────┐
 │ one method per command · keeps invariants H-1 (hash = head) and S-1 (seals)│
 └──┬──────────┬───────────┬───────────┬──────────┬──────────┬────────────────┘
    │          │           │           │          │          │
 ┌──▼───┐ ┌────▼─────┐ ┌───▼────┐ ┌────▼────┐ ┌───▼────┐ ┌───▼──────┐   INSIGHT LAYER
 │Trans-│ │Version-  │ │Hash-   │ │Change-  │ │UndoRedo│ │TreePrinter│  (read-only)
 │action│ │Table     │ │Table   │ │Log      │ │(2 stks)│ │Exporter   │
 │Mgr   │ │roots,meta│ │head k→v│ │key→event│ └────────┘ │HashViz    │
 │(Stack│ │seals,time│ │+ tags  │ └─────────┘            │Stats      │
 │ ops) │ │binary srch│ └───────┘                        └─────┬─────┘
 └──┬───┘ └────┬─────┘                                         │ reads
    │          │ roots                                         │
    │   ┌──────▼──────────────────────────────┐   TraceSink*   │
    └──►│ PersistentAVL (pure functions)      │◄───────────────┤ (events → TRACE text)
        │ insert / markDeleted / get / range  │                │
        │ prefix  ·  Diff (two-stack walk)    │◄───────────────┘
        └──────┬──────────────────────────────┘
               │ allocates immutable nodes (with Merkle hash, bornIn)
        ┌──────▼──────┐     ┌────────────┐
        │  NodePool   │     │ PointerSet │ (open addressing; used by TREE --compare,
        │  (arena)    │     │            │  EXPORT, VERIFY ALL)
        └─────────────┘     └────────────┘
 Shared utilities: DynamicArray<T>, Stack<T>, Merkle (FNV-1a 64), Clock
```
Single-threaded and synchronous. Only the interface layer touches `std::cin`/`std::cout`; insight modules write to an `std::ostream&` they are given.

## 3. Technology decisions
| Area | Choice | Why |
|---|---|---|
| Language | C++17 | Course language |
| Build | CMake ≥ 3.16 + Ninja | One command on macOS/Windows/Linux; VS Code CMake Tools |
| Compiler | Apple clang (macOS), g++ ≥ 9 (MinGW-w64 UCRT64 / Linux), MSVC 2019+ | Free, standard |
| Tests | Own `TestFramework.h` + CTest | No third-party libraries |
| Colours | ANSI escape codes through our `Ansi` helper | Plain `std::cout`, no library |
| Pictures | Graphviz `.dot` text + self-written HTML/SVG | Plain file output; Graphviz is optional, only for viewing |
| Leak check | macOS `leaks`; Windows Dr. Memory; Linux Valgrind / ASan | NFR-03 |
| Third-party libraries | **None** | Course rule |

## 4. Repository layout
```
final dsa project/                 (git repo "chronodb")
├─ CLAUDE.md  README.md  CMakeLists.txt  .gitignore
├─ .vscode/                        extensions.json, settings.json, launch.json
├─ docs/                           00..08, PROPOSAL.md, MENTOR_BRIEF.md
├─ include/chronodb/
│   ├─ DynamicArray.h  Stack.h            (templates, header-only)
│   ├─ AVLNode.h  NodePool.h  PointerSet.h  Merkle.h
│   ├─ Trace.h                            (TraceSink interface + TraceEvent)
│   ├─ PersistentAVL.h  Diff.h
│   ├─ VersionTable.h  Clock.h  HashTable.h  ChangeLog.h
│   ├─ TransactionManager.h  UndoRedo.h
│   ├─ TreePrinter.h  Exporter.h  HashViz.h  Stats.h
│   ├─ Ansi.h  Suggest.h  Demo.h
│   └─ ChronoDB.h  CommandParser.h
├─ src/                            one .cpp per non-template header + main.cpp
├─ tests/                          TestFramework.h, test_main.cpp, test_*.cpp (see 05_Testing.md)
├─ bench/benchmark.cpp
├─ demo/story.txt                  guided story (DEMO)  ·  demo/quick.txt (RUN smoke test)
├─ exports/                        EXPORT output goes here (git-ignored)
└─ report/REPORT_OUTLINE.md
```

## 5. Components and interfaces (draft contract)

### 5.1 DynamicArray<T>, Stack<T>
```cpp
template <typename T> class DynamicArray { public:
    void push_back(const T&);  void pop_back();  T& operator[](size_t);  const T& operator[](size_t) const;
    T& back();  size_t size() const;  size_t capacity() const;  bool empty() const;  void clear();   // + rule of three; capacity() added at T-01 (growth test)
};
template <typename T> class Stack { public:
    void push(const T&);  void pop();  T& top();  const T& top() const;  bool empty() const;  size_t size() const;  void clear();
};
```

### 5.2 AVLNode, NodePool, Merkle
```cpp
struct AVLNode {                       // immutable after construction
    const std::string key, value;
    const bool        deleted;         // tombstone (D-04)
    const AVLNode* const left;
    const AVLNode* const right;
    const int         height;
    const int         bornIn;          // version that created this node (for TRACE/TREE)
    const uint64_t    hash;            // Merkle hash of this subtree (D-12)
    const size_t      size;            // nodes in this subtree (added at T-10 so DIFF can report totals in O(1))
};
namespace merkle {
uint64_t fnv1a(const std::string& bytes, uint64_t seed = 14695981039346656037ULL);  // T-00 fix: the draft dropped the last digit of the 64-bit offset basis
uint64_t nodeHash(const std::string& key, const std::string& value, bool deleted,
                  uint64_t leftHash, uint64_t rightHash);           // leaf child hash = 0
uint64_t seal(uint64_t prevSeal, uint64_t rootHash, const std::string& author,
              const std::string& message, long long time);
}
class NodePool { public:               // D-03 arena: owns every node
    const AVLNode* make(const std::string& k, const std::string& v, bool deleted,
                        const AVLNode* l, const AVLNode* r, int bornIn);  // computes height + hash
    size_t allocated() const;
    ~NodePool();                       // non-copyable
};
```

### 5.3 Trace events (keeps the core pure)
```cpp
struct TraceEvent { enum Kind { COMPARE, GO_LEFT, GO_RIGHT, COPY, CREATE, IMBALANCE,
                                ROTATE_LL, ROTATE_RR, ROTATE_LR, ROTATE_RL, TOMBSTONE, DONE } kind;
                    std::string key; int balance; int nodesCreated; };
class TraceSink { public: virtual ~TraceSink() = default; virtual void on(const TraceEvent&) = 0; };
```
Core functions take `TraceSink* trace = nullptr`. When it is null nothing happens (zero cost apart from one pointer check). The CLI's sink turns events into the coloured TRACE lines. It lives in `CommandParser` as the private class `CliTrace` (T-17); the PLAY loop also lives in `CommandParser.cpp` (T-19), because the CMake file has no separate source for either (decided at T-00).

### 5.4 PersistentAVL and PointerSet
```cpp
struct KeyValue { std::string key, value; };   // added at T-00 (used below but never defined)
namespace pavl {
const AVLNode* insert(NodePool&, const AVLNode* root, const std::string& key, const std::string& val,
                      int bornIn, TraceSink* trace = nullptr);
const AVLNode* markDeleted(NodePool&, const AVLNode* root, const std::string& key, int bornIn,
                           bool& found, TraceSink* trace = nullptr);
bool   get(const AVLNode* root, const std::string& key, std::string& out);     // false if absent/tombstone
void   range(const AVLNode* root, const std::string& lo, const std::string& hi, DynamicArray<KeyValue>& out);
void   prefix(const AVLNode* root, const std::string& prefix, DynamicArray<KeyValue>& out);   // KEYS
size_t liveCount(const AVLNode* root);         // O(n); STATS keeps a running counter instead
int    height(const AVLNode*);  int balanceFactor(const AVLNode*);
}
class PointerSet { public:             // open addressing + linear probing (contrast with HashTable's chaining)
    bool insert(const void* p);        // false if already present
    bool contains(const void* p) const;
    size_t size() const;  void clear();
};
```

### 5.5 VersionTable and Clock
```cpp
struct VersionInfo { const AVLNode* root; std::string author, message; long long time;
                     size_t liveKeys; size_t newNodes; int parent; uint64_t rootHash, seal; };
class VersionTable { public:
    VersionTable();                                     // v0: empty, author "system", seal = merkle::seal(0, 0, ...)
    int  commit(const AVLNode* root, const std::string& author, const std::string& msg,
                long long time, size_t liveKeys, size_t newNodes);   // computes rootHash + seal
    bool exists(int v) const;   int head() const;   const AVLNode* rootOf(int v) const;
    const VersionInfo& info(int v) const;
    int  atOrBefore(long long time) const;              // binary search on time; -1 if before v1 (D-13)
    int  firstBrokenSeal() const;                       // VERIFY ALL; -1 if intact
#ifdef CHRONODB_DEMO_TOOLS
    void forgeRootForDemo(int v, const AVLNode* forged);  // TAMPER: swaps the root, does NOT re-seal
#endif
};
class Clock { public:
    long long now();                    // real time, or the simulated time (+60 s per change)
    void setFixed(long long t);  void useReal();  bool isFixed() const;
    static bool parse(const std::string& text, long long& out);       // "YYYY-MM-DD HH:MM"
    static std::string format(long long t);
};
```
Times must be non-decreasing for the binary search: with the real clock this holds naturally; `CLOCK` refuses to go back in time (`✖ clock cannot move backwards`).

### 5.6 HashTable, ChangeLog, tags
```cpp
class HashTable { public:              // D-10: separate chaining, FNV-1a, resize ×2 at load 0.75
    void put(const std::string& k, const std::string& v);  bool get(const std::string& k, std::string& out) const;
    bool erase(const std::string& k);  void clear();  size_t size() const;  size_t bucketCount() const;
    double loadFactor() const;  size_t longestChain() const;
    size_t chainLength(size_t bucket) const;  void bucketKeys(size_t bucket, DynamicArray<std::string>& out) const; // HASHVIZ
};
struct ChangeEvent { int version; std::string value; bool deleted; std::string cause; }; // cause: SET/DEL/ROLLBACK/UNDO/REDO
class ChangeLog { public:              // D-09: per-key list of events
    void record(const std::string& key, const ChangeEvent& ev);
    void history(const std::string& key, DynamicArray<ChangeEvent>& out) const;
    bool last(const std::string& key, ChangeEvent& out) const;
};
```
Tags: a second `HashTable` instance mapping tag name → version number (as text). There is no separate structure on purpose: it shows the hash table is reusable.
ROLLBACK/UNDO/REDO/CHECKOUT log events only for keys whose value actually changed, found with **Diff(old head, new head)**. This is the same diff used for the hash-table update (D-05).

### 5.7 Diff
```cpp
struct Change { enum Kind { ADDED, REMOVED, CHANGED } kind; std::string key, oldValue, newValue; };
struct DiffStats { size_t visited, totalA, totalB, skippedByPointer, skippedByHash; };
void diff(const AVLNode* a, const AVLNode* b, DynamicArray<Change>& out, DiffStats& stats);
```
Two in-order iterators on our own `Stack<const AVLNode*>`, merged by key. When both sides are about to enter the same pointer (or, D-12, subtrees with equal Merkle hash **and** equal key range), skip the whole subtree. Tombstones count as absent. Worst case O(n), and the stats line makes that visible.

### 5.8 TransactionManager and UndoRedo
```cpp
struct StagedOp { enum Kind { SET, DEL } kind; std::string key, value; };
class TransactionManager { public:
    bool begin();  bool isOpen() const;  size_t staged() const;
    void stage(const StagedOp&);  void takeAll(DynamicArray<StagedOp>& outInOrder);  void abort();
};
class UndoRedo { public:               // D-15: two stacks of version ids
    void recordChange(int previousHead);       // push to undo, clear redo
    bool canUndo() const;  bool canRedo() const;
    int  undo(int currentHead);                 // returns target version, moves current to redo
    int  redo(int currentHead);                 // returns target version, moves current to undo
};
```

### 5.9 Insight layer (read-only)
```cpp
class TreePrinter { public:
    TreePrinter(const Ansi&, size_t maxNodes = 63);
    void print(std::ostream&, const AVLNode* root) const;
    void printCompare(std::ostream&, const AVLNode* root, const AVLNode* other,
                      size_t& newCount, size_t& sharedCount) const;   // PointerSet of 'other'
};
namespace exporter {
bool toDot (const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb);
bool toHtml(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb);
}
void hashViz(std::ostream&, const HashTable&, const Ansi&);
struct StatsReport { int versions; size_t liveKeys, nodesAllocated, copyEverythingNodes;
                     size_t hashSize, buckets, longestChain; double loadFactor; };
```
EXPORT layout idea for HTML (owner designs it): x = in-order position among the union of nodes, y = depth, shared nodes drawn once, two root labels. The `.dot` file needs no layout, because Graphviz does it.

### 5.10 Interface layer
```cpp
class Ansi { public: explicit Ansi(bool on);  void set(bool on);  bool on() const;
    std::string green(const std::string&) const;  /* red, yellow, grey, cyan, bold */
    std::string okMark() const;  std::string errMark() const;  std::string arrow() const;  std::string dot() const; };  // added at T-00: ✔/OK, ✖/ERR, →/->, · / |
namespace suggest {
size_t editDistance(const std::string& a, const std::string& b);      // DP, O(|a|·|b|)
bool   closest(const std::string& word, const char* const* commands, size_t n, std::string& out); // ≤ 2 edits
}
class Demo { public: Demo(CommandParser&, std::istream& keyboard);
    bool run(const std::string& file, std::ostream& out, bool pauses); };
class CommandParser { public: CommandParser(ChronoDB&, Ansi&);
    bool execute(const std::string& line, std::ostream& out);   // false on EXIT
    std::string prompt() const; };
```

### 5.11 ChronoDB facade
```cpp
struct Status { bool ok; std::string message; };
class ChronoDB { public:
    // core
    Status set(const std::string& k, const std::string& v);   Status del(const std::string& k);
    bool   get(const std::string& k, std::string& out) const;
    Status getAt(const std::string& k, const std::string& ref, std::string& out, bool& found) const;
    Status range(const std::string& lo, const std::string& hi, const std::string& ref, DynamicArray<KeyValue>& out) const;
    Status keys(const std::string& prefix, DynamicArray<KeyValue>& out) const;
    Status diff(const std::string& refA, const std::string& refB, DynamicArray<Change>& out, DiffStats& st) const;
    Status rollback(const std::string& ref);   Status undo();   Status redo();
    Status begin();  Status commit(const std::string& msg);  Status abort();
    Status history(const std::string& k, DynamicArray<ChangeEvent>& out) const;
    Status blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const;
    Status tag(const std::string& ref, const std::string& name, bool force);
    Status verify(const std::string& refOrAll, int& firstBroken) const;
    Status tamper(const std::string& k, const std::string& v, const std::string& ref);   // demo builds only
    Status resolve(const std::string& ref, int& version) const;   // vN, @vN, @tag, @"time", @head
    // settings / insight
    void setAuthor(const std::string&);  void setTrace(TraceSink*);  Clock& clock();
    const VersionTable& versions() const;  const HashTable& table() const;  StatsReport stats() const;
    const HashTable& tags() const;      // added at T-00: TAGS, tags in LOG and the prompt (FR-21/27)
    size_t stagedCount() const;         // added at T-00: prompt "tx 3 staged" (FR-27)
};
```

## 6. Complexity targets (verify against the code before the report)
n = keys in the tree (including tombstones), H ≤ 1.44·log₂(n+2), V = versions, k = results, c = changes to one key, d = keys that differ, L = key length, C = number of commands.
| Operation | Time | New space | Note |
|---|---|---|---|
| SET / DEL | O(log n) (×L for comparisons) | O(log n) nodes | Merkle hash adds O(1) + O(L) per new node |
| GET head | O(1) average, O(n) worst | 0 | worst case: every key in one chain |
| GET @vN | O(log n) | 0 | |
| GET @tag | O(1) average + O(log n) | 0 | |
| GET @"time" | **O(log V)** binary search + O(log n) | 0 | |
| RANGE / KEYS prefix | O(log n + k) | O(k) | pruning; tombstones visited but not output |
| DIFF | O(n) worst; about O(d·log n) when subtrees are still shared | O(H) stacks | stats line shows the real count |
| ROLLBACK / UNDO / REDO | O(1) for the version + D-05 hash update | 0 nodes | |
| COMMIT of m ops / ABORT | O(m log n) / O(m) | O(m log n) / 0 | |
| HISTORY / BLAME | O(c) / O(1) | | change log |
| TREE | O(n) (capped at 63 nodes printed) | O(H) | |
| TREE --compare, EXPORT | O(n_A + n_B) expected | O(n_A) PointerSet | |
| PLAY a..b | Σ O(n_i) | | |
| VERIFY vN | O(n) recompute | | |
| VERIFY ALL | O(V + U) where U = unique nodes over all versions | O(U) PointerSet | without the set it would be O(V·n) |
| HASHVIZ | O(buckets + n) | | |
| Did you mean | O(C·L²) | O(L²) or O(L) | edit-distance DP |
| STATS | O(1) counters; longestChain() is O(buckets + n) | | counters kept at every commit; the longest-chain figure scans the buckets (GUI-01 correction) |
| Copy-everything baseline | O(n) per update | O(n) per update | STATS counts Σ liveKeys(v) |

## 7. Memory ownership (D-03)
Options to teach: reference counting, arena, mark-and-sweep. Proposed: **arena (`NodePool`)**. History is never erased, so nearly every node stays reachable until exit. Only aborted-transaction nodes, temporary rotation copies and TAMPER's forged nodes become garbage, and the arena frees them at exit. PointerSet, DynamicArray, Stack and HashTable each own their own memory (rule of three).

## 8. Non-functional design
- Performance: 100,000 SETs in seconds (Release build). TRACE and colour are off in the benchmark.
- Robustness: the parser validates argument counts and version references; nothing throws past `main`.
- Deterministic tests: `CLOCK` fixed, `COLOR OFF`, fixed random seed.
- Maintainability: one class per file; every public function has a complexity comment.

## 9. Error handling
User errors are `Status{false, "<message>"}` from `ChronoDB`. `CommandParser` adds `✖`/`ERR` and colour. Messages are listed in PRD §14. Internal invariants use `assert` (Debug builds).

## 10. Validation strategy
Unit tests per module, integration tests through `ChronoDB`, end-to-end tests through `CommandParser` (COLOR OFF, fixed CLOCK) comparing exact text, randomised persistence + VERIFY test (AC-03), hash consistency (AC-11), golden-text tests for TREE/TRACE (AC-15/16), leak check, benchmark. See `05_Testing.md`.

## 11. Decision records
Format: Decision / Status / Context / Options / Choice and rationale / Trade-offs / Open questions.
| ID | Decision | Status | Choice |
|---|---|---|---|
| D-01 | Value type | proposed | `std::string` |
| D-02 | Key order | proposed | `std::string` `<` (byte order) |
| D-03 | Node memory | **decided** (2026-11-20, Farhan; Hamza + Shivam to confirm) | Arena `NodePool` (§7). Full record below |
| D-04 | Deletion | **decided** | Tombstones only. Real persistent delete is removed from scope and discussed in the report as an improvement |
| D-05 | Hash table after ROLLBACK/UNDO/REDO | **decided** (2026-11-20, see record below) | Rebuild O(n) vs apply Diff(head, target), O(d log n) typical / O(n) worst. Applying the diff also feeds the ChangeLog, so one mechanism does both |
| D-06 | Transactions | **decided** (2026-11-20, see record below) | One COMMIT = one version; no nesting. **OPEN**: should GET inside a transaction see staged values? |
| D-07 | `std::vector` in core | proposed | Not used; own DynamicArray |
| D-08 | SET to the same value | proposed | Still creates a version |
| D-09 | HISTORY storage | proposed | Per-key change list, O(c) (instead of scanning versions, O(V log n)) |
| D-10 | Hash collisions | proposed | Separate chaining, FNV-1a 64, ×2 at load 0.75 |
| D-11 | Time source | proposed | `Clock`: real `system_clock` seconds, or a fixed simulated clock (+60 s per change) |
| D-12 | Merkle hashing | proposed | FNV-1a 64 over (key, value, deleted, leftHash, rightHash). Diff may also skip on equal hash + equal key range. A hash collision chance of about 2⁻⁶⁴ is accepted and stated in the report (uncertain: FNV is not cryptographic, so it is "tamper-evident against accidents and naive forgery", not secure against a determined attacker) |
| D-13 | Time query rule | proposed | "latest version with time ≤ t"; time before v1 → error |
| D-14 | Visual output | proposed | ANSI colours via `Ansi`; Unicode symbols only when colour is on; plain ASCII when off |
| D-15 | Undo/redo semantics | proposed | Two stacks of version ids. UNDO/REDO each create one new version (like ROLLBACK). Any normal change clears redo. ROLLBACK counts as a normal change |
| D-16 | Trace design | proposed | Observer interface `TraceSink*` passed into the core; null = off; never changes node counts |
| D-17 | TAMPER | proposed | Only compiled with `CHRONODB_DEMO_TOOLS` (ON by default for the demo build, OFF for the release build). It forges new nodes and swaps a stored root without re-sealing. It never modifies an existing node, so there is no undefined behaviour |

Write the full 7-field record here when a decision becomes **decided**.

### D-03 — Node memory ownership
- **Decision:** Who frees the immutable `AVLNode`s, given that many versions share them?
- **Status:** Decided 2026-11-20 by M. Farhan Abid on behalf of the team; Hamza Safdar and Shivam Kumar to confirm (initial and date here: ____ / ____).
- **Context:** Path copying makes nodes shared: one node can have parents in many versions (e.g. a subtree reused by v1 and v2). No node owns its children, so a recursive "delete left and right" destructor would free nodes that other versions still use (dangling pointers, then a double free). History is never erased (FR-07, FR-22), so almost every node stays reachable from some version until the program exits. The only garbage is TAMPER's forged nodes and temporary copies made during rotations, and both are bounded by the work done. Grading requires 0 leaks (AC-12).
- **Options:** (1) Reference counting: a counter per node, updated on every share and unshare, cascading frees; frees garbage early, but needs a mutable counter inside a `const` node and careful code on every path. (2) Arena `NodePool`: one owner records every node it makes and deletes them all in its destructor. (3) Mark-and-sweep: periodically mark nodes reachable from all roots and free the rest; reclaims garbage, but needs a mark flag, a list of all nodes anyway, and an O(total nodes) pass.
- **Choice and rationale:** (2) Arena. Because history is never erased, early reclamation (the only advantage of 1 and 3) would recover almost nothing. The arena makes `make` amortised O(1), makes double frees impossible (nodes never free each other), keeps `AVLNode` fully `const`, and gives an exact `allocated()` count for STATS and the benchmark.
- **Trade-offs:** Garbage nodes are not reclaimed until the `NodePool` is destroyed, so memory only grows during a run. That is acceptable because the garbage is bounded and small. Nodes must never be deleted anywhere else, and `NodePool` is non-copyable so two pools can never free the same node.
- **Open questions:** Should the leak test assert that the number of nodes freed in `~NodePool` equals `allocated()` (06_Deployment §4)? Proposed: yes, in test_avl.cpp (T-04). If D-18 branches are ever deleted, revisit (mark-and-sweep would then reclaim real memory).

### D-05 — Keeping the hash table (and ChangeLog) correct after ROLLBACK / UNDO / REDO / COMMIT
- **Decision:** How does the head hash table follow the head when it jumps to another version's state?
- **Status:** Decided 2026-11-20 (Farhan; Hamza + Shivam to confirm), implemented in T-14 (`ChronoDB::applyHeadChange`).
- **Context:** Invariant H-1 says the hash table always equals the head tree. ROLLBACK, UNDO, REDO and a multi-op COMMIT replace the head root in one step. HISTORY/BLAME also need an event for every key whose value changed.
- **Options:** (1) Rebuild the hash table from the new head tree: always O(n), and the ChangeLog would still need a separate comparison. (2) Apply Diff(old head, new head): put/erase only the keys that differ, O(d log n) when subtrees are shared, O(n) worst case.
- **Choice and rationale:** (2). One Diff feeds both the hash table and the ChangeLog (cause ROLLBACK/UNDO/REDO/COMMIT), and nearby versions differ in few keys.
- **Trade-offs:** A far rollback costs O(n) (the DIFF stats show it). Plain SET/DEL skip the Diff and update directly, O(log n).
- **Open questions:** none.

### D-06 — Transaction semantics
- **Decision:** Versions per COMMIT, nesting, and what GET sees inside a transaction.
- **Status:** Decided 2026-11-20 (Farhan; Hamza + Shivam to confirm), implemented in T-11/T-14.
- **Context:** FR-08 needs atomic groups of changes; PRD §14 forbids nesting.
- **Options:** GET inside a transaction either (a) reads the committed head or (b) reads staged values (read-your-writes, needs an overlay lookup over the staged ops).
- **Choice and rationale:** One COMMIT = one version; no nesting; **(a)**: GET reads the committed head, which keeps the O(1) fast path simple and makes ABORT trivially safe. COMMIT is all-or-nothing: if a staged DEL names a missing key, nothing is applied and the transaction closes.
- **Trade-offs:** A user cannot read their own staged values before COMMIT; the prompt shows how many changes are staged instead.
- **Open questions:** none.

## 12. Open questions
Q-1 `std::vector` (instructor) · Q-2 D-05 · Q-3 D-06 read-your-writes · Q-4 how big a tree TREE should print by default (63 nodes proposed).

## 13. GUI layer (added in GUI-01)
- `gui/` holds the desktop app `chronodb_gui` (Dear ImGui v1.91.5 + GLFW 3.4, fetched by CMake `FetchContent`; OpenGL 3.2 core). Option `CHRONODB_GUI` (default ON); `-DCHRONODB_GUI=OFF` builds only the console, tests and benchmark.
- **The GUI only calls the `ChronoDB` facade** (and, for the "Try an insert" preview, `pavl::insert` on its own sandbox `NodePool` with a recording `TraceSink`). No core structure is changed for the GUI; any list in GUI code uses our `DynamicArray` / `Stack`.
- **Glass is drawn, not blurred:** gradient background + soft blobs + layered shadows + translucent rounded panels (DESIGN_SPEC §5), because ImGui cannot blur what is behind a window.
- Files: `gui/include/chronodb_gui/` (App, Theme, Fonts, Glass, Widgets, Motion, TreeView, Sections) and `gui/src/` (one .cpp per header + one per page section + `main_gui.cpp`).
- Branches (old D-18) were removed from scope in GUI-01.

## 14. Console menu (added in CON-01..05)
- **Interface layer:** `ConsoleUI` (`include/chronodb/ConsoleUI.h`, `src/ConsoleUI.cpp`) is a toolkit: header, menu, ask, askNumber, askYesNo, pickFromList, paged table, ok / warn / err / tip. All of it reads an `std::istream` and writes an `std::ostream`, so every screen is testable. Monochrome styles; a plain mode prints no ANSI codes.
- **`ConsoleApp`** (`include/chronodb/ConsoleApp.h`, `src/ConsoleApp.cpp`) is the menu app. It calls only the `ChronoDB` facade and the read-only helpers `TreePrinter`, `HashViz`, `Exporter::toHtml` and `suggest::editDistance`. Lists use `DynamicArray`.
- **`CommandParser` is kept as the engine** for the GUI's Guided Demo and sample data, the tests, `demo/story.txt`, the console's expert mode, file import and the step-by-step TRACE. `RUN` is implemented inside `CommandParser`; `Demo.h/.cpp` and the `DEMO` command were removed (the GUI parses the story itself).
- `src/main.cpp`: the menu by default, `--plain`, and `--commands` for the command line. No core data structure changed.
