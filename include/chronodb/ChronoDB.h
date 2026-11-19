#pragma once
// ChronoDB — facade: one method per command; owns every module below it (TRD §2).
// Owner: Farhan (T-13) for the wiring; each method delegates to its module's owner code.
// Contract: TRD §5.8. Errors are Status{false, "ERR ..."} with the exact texts of PRD §14.

#include <cstddef>
#include <string>

#include "chronodb/ChangeLog.h"
#include "chronodb/Diff.h"
#include "chronodb/DynamicArray.h"
#include "chronodb/HashTable.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/TransactionManager.h"
#include "chronodb/VersionTable.h"

struct Status {
    bool ok;
    std::string message;     // printed by CommandParser; on failure it starts with "ERR"
};

class ChronoDB {
public:
    /// SET k v: new version (or staged inside a transaction). O(log n) + O(1) avg hash update.
    Status set(const std::string& k, const std::string& v);

    /// DEL k: tombstone in a new version (or staged); "ERR key not found" if absent. O(log n).
    Status del(const std::string& k);

    /// GET k at head via the hash-table fast path; false if absent. O(1) average.
    bool get(const std::string& k, std::string& out) const;

    /// GET k @vN: found = false if absent/deleted; error if version does not exist. O(log n).
    Status getAt(const std::string& k, int version, std::string& out, bool& found) const;

    /// RANGE lo hi [@vN]: live pairs in key order; version -1 = head. O(log n + k).
    Status range(const std::string& lo, const std::string& hi, int version, DynamicArray<KeyValue>& out) const;

    /// DIFF vA vB: changes from a to b. O(n) worst case (TRD §6).
    Status diff(int a, int b, DynamicArray<Change>& out) const;

    /// ROLLBACK vN: new head whose root equals vN's root. O(1) + hash update cost (D-05).
    Status rollback(int v);

    /// BEGIN: open a transaction. O(1).
    Status begin();

    /// COMMIT [msg]: apply staged ops as ONE new version. O(m log n).
    Status commit(const std::string& msg);

    /// ABORT: drop staged ops; head, tree and hash untouched. O(m).
    Status abort();

    /// HISTORY k: every event of k, oldest first. O(c).
    Status history(const std::string& k, DynamicArray<ChangeEvent>& out) const;

    /// BLAME k: last event of k and the metadata of its version. O(1) average.
    Status blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const;

    /// AUTHOR name: author recorded on following versions (default "anonymous"). O(1).
    void setAuthor(const std::string& a);

    /// Latest version id. O(1).
    int head() const;

    /// Total tree nodes allocated (STATS). O(1).
    std::size_t nodeCount() const;

    /// Metadata of version v, for LOG (precondition: 0 <= v <= head()). O(1). Added at T-00 for FR-12.
    const VersionInfo& versionInfo(int v) const;

    /// Number of live keys at head, for STATS. O(1). Added at T-00 for FR-14.
    std::size_t keyCount() const;

private:
    NodePool pool;                  // owns every tree node (D-03)
    VersionTable versions;          // v0..vH
    HashTable latest;               // head fast path (H-1)
    ChangeLog changes;              // HISTORY / BLAME
    TransactionManager txn;         // BEGIN / COMMIT / ABORT
    std::string author = "anonymous";
};
