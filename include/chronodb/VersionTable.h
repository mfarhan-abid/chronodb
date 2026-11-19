#pragma once
// VersionTable — versions v0..vH: root pointer, metadata, Merkle seal; binary search by time.
// Task T-08 (forgeRootForDemo is used by T-26). Contract: TRD §5.5.

#include <cstddef>
#include <cstdint>
#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

struct VersionInfo {
    const AVLNode* root;
    std::string author, message;
    long long time;              // seconds since epoch (D-11)
    std::size_t liveKeys;        // for STATS (copy-everything = sum of liveKeys)
    std::size_t newNodes;        // nodes this version allocated (TRACE/STATS)
    int parent;                  // previous version (branches, D-18)
    std::uint64_t rootHash, seal;
};

class VersionTable {
public:
    /// Creates v0: empty, author "system", seal = merkle::seal(0, 0, ...). O(1).
    VersionTable();

    /// Appends a version; computes rootHash and the seal chained to the previous one. Returns its id. Amortised O(1).
    int commit(const AVLNode* root, const std::string& author, const std::string& msg,
               long long time, std::size_t liveKeys, std::size_t newNodes);

    /// True if 0 <= v <= head(). O(1).
    bool exists(int v) const;

    /// Id of the latest version. O(1).
    int head() const;

    /// Root of version v (precondition: exists(v)). O(1).
    const AVLNode* rootOf(int v) const;

    /// Metadata of version v (precondition: exists(v)). O(1).
    const VersionInfo& info(int v) const;

    /// Latest version with time <= t (binary search, D-13); -1 if t is before v1. O(log V).
    int atOrBefore(long long time) const;

    /// First version whose seal no longer matches (VERIFY ALL); -1 if intact. O(V) (+ node checks, T-26).
    int firstBrokenSeal() const;

#ifdef CHRONODB_DEMO_TOOLS
    /// TAMPER: replaces v's root with a forged tree WITHOUT re-sealing (D-17, demo builds only). O(1).
    void forgeRootForDemo(int v, const AVLNode* forged);
#endif

private:
    DynamicArray<VersionInfo> versions;   // index = version number; v0 is always present
};
