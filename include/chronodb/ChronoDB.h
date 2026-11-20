#pragma once
// ChronoDB — facade: one method per command; owns every module below it and keeps the invariants
// H-1 (hash table = head) and S-1 (seals). Contract: TRD §5.11.
// Task T-14 (with T-12 rollback consistency and T-25 undo/redo).
// Version references (vN, @vN, @tag, @"YYYY-MM-DD HH:MM", @head) arrive as strings and go through resolve().
// Errors: Status{false, "<message>"} with the texts of PRD §14 (CommandParser adds ✖/ERR and colour).

#include <cstddef>
#include <string>

#include "chronodb/ChangeLog.h"
#include "chronodb/Clock.h"
#include "chronodb/Diff.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/HashTable.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/PointerSet.h"
#include "chronodb/Stats.h"
#include "chronodb/Trace.h"
#include "chronodb/TransactionManager.h"
#include "chronodb/UndoRedo.h"
#include "chronodb/VersionTable.h"

struct Status {
    bool ok;
    std::string message;
};

class ChronoDB {
public:
    // ---- core ----
    /// SET k v: new version (or staged inside a transaction). O(log n) + O(1) average hash update.
    Status set(const std::string& k, const std::string& v);
    /// DEL k: tombstone in a new version (or staged); "key not found" if absent. O(log n).
    Status del(const std::string& k);
    /// GET k at head via the hash-table fast path; false if absent. O(1) average.
    bool get(const std::string& k, std::string& out) const;
    /// GET k @ref: found = false if absent/deleted. O(log n) (+ O(log V) for a time ref).
    Status getAt(const std::string& k, const std::string& ref, std::string& out, bool& found) const;
    /// RANGE lo hi @ref: live pairs in key order. O(log n + k).
    Status range(const std::string& lo, const std::string& hi, const std::string& ref, DynamicArray<KeyValue>& out) const;
    /// KEYS prefix: live keys at head starting with prefix, in order. O(log n + k).
    Status keys(const std::string& prefix, DynamicArray<KeyValue>& out) const;
    /// DIFF refA refB with statistics. O(n) worst case (TRD §6).
    Status diff(const std::string& refA, const std::string& refB, DynamicArray<Change>& out, DiffStats& st) const;
    /// ROLLBACK ref: new head equal to ref; 0 new nodes. O(1) + D-05 hash update.
    Status rollback(const std::string& ref);
    /// UNDO: new version equal to the state before the last change. O(1) + D-05 hash update.
    Status undo();
    /// REDO: re-apply the last undone change as a new version. O(1) + D-05 hash update.
    Status redo();
    /// BEGIN. O(1).
    Status begin();
    /// COMMIT [msg]: staged ops become ONE version. O(m log n).
    Status commit(const std::string& msg);
    /// ABORT: drop staged ops; nothing else changes. O(m).
    Status abort();
    /// HISTORY k: every event of k, oldest first. O(c).
    Status history(const std::string& k, DynamicArray<ChangeEvent>& out) const;
    /// BLAME k: last event of k and its version's metadata. O(1) average.
    Status blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const;
    /// TAG ref name [--force]. O(1) average.
    Status tag(const std::string& ref, const std::string& name, bool force);
    /// VERIFY ref|ALL: firstBroken = first forged version or -1. O(n) for one version, O(V + U) for ALL.
    Status verify(const std::string& refOrAll, int& firstBroken) const;
    /// TAMPER k v @ref (demo builds only, D-17). O(log n).
    Status tamper(const std::string& k, const std::string& v, const std::string& ref);
    /// Turns vN, @vN, @tag, @"time", @head into a version number. O(1) / O(1) avg / O(log V).
    Status resolve(const std::string& ref, int& version) const;

    // ---- settings / insight ----
    /// AUTHOR name for later versions (default "anonymous"). O(1).
    void setAuthor(const std::string& a);
    /// TRACE ON (sink) / OFF (nullptr); passed into every core insert/delete (D-16). O(1).
    void setTrace(TraceSink* sink);
    /// The clock used for new versions (CLOCK command). O(1).
    Clock& clock();
    /// Read-only version table (LOG, TREE, PLAY, EXPORT). O(1).
    const VersionTable& versions() const;
    /// Read-only head hash table (HASHVIZ). O(1).
    const HashTable& table() const;
    /// Read-only tag table: name -> version as text (TAGS, LOG, prompt). O(1). Added at T-00 (FR-21 needs it).
    const HashTable& tags() const;
    /// Number of staged ops in the open transaction (prompt "tx 3 staged"). O(1). Added at T-00 (FR-27 needs it).
    std::size_t stagedCount() const;
    /// Numbers for the STATS meter. O(1) (counters kept at every commit).
    StatsReport stats() const;

    // ---- stretch (FR-29) ----
    /// BRANCH name [@ref]: new named head from a version. O(1).
    Status branch(const std::string& name, const std::string& ref);
    /// CHECKOUT name: switch the head to that branch. O(1) + D-05 hash update.
    Status checkout(const std::string& name);

private:
    NodePool pool;                     // owns every tree node (D-03)
    VersionTable versionTable;         // v0..vH, seals
    HashTable latest;                  // head fast path (H-1)
    HashTable tagTable;                // tag name -> version number as text
    ChangeLog changes;                 // HISTORY / BLAME
    TransactionManager txn;            // BEGIN / COMMIT / ABORT
    UndoRedo undoRedo;                 // UNDO / REDO
    Clock clk;                         // real or simulated time
    std::string author = "anonymous";
    TraceSink* trace = nullptr;        // null = TRACE OFF
    std::size_t copyEverything = 0;    // running sum of live keys over v1..vH (STATS, AC-26)

    /// Root of the head version. O(1).
    const AVLNode* headRoot() const;
    /// Appends a version for root at clk.now(), with the current live-key count. O(1) amortised.
    int commitVersion(const AVLNode* root, const std::string& msg, std::size_t newNodes);
    /// D-05: brings the hash table and ChangeLog from oldRoot's state to newRoot's state using Diff. O(d log n) typical.
    void applyHeadChange(const AVLNode* oldRoot, const AVLNode* newRoot, int version, const char* cause);
    /// VERIFY helper: re-hashes every node under n not yet in checked; false at the first mismatch. O(new nodes).
    static bool nodesHashCorrectly(const AVLNode* n, PointerSet& checked);
    /// ROLLBACK/UNDO/REDO core: new head version whose root is target's root (0 new nodes). Returns the new id.
    int moveHeadTo(int target, const std::string& msg, const char* cause);
};
