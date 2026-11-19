#include "chronodb/VersionTable.h"

#include <cassert>

#include "chronodb/Merkle.h"

// Task T-08 (FR-03/07/12/20/25, TRD §5.5).
// A version is one VersionInfo in a DynamicArray, indexed by its number. Each version's seal hashes the previous
// seal together with its own root hash and metadata, so the seals form a chain: changing anything about an old
// version breaks its seal and every later one (hash chain, MENTOR_BRIEF 3.16).

namespace {
const char* const V0_AUTHOR = "system";
const char* const V0_MESSAGE = "empty database";
}  // namespace

VersionTable::VersionTable() {
    const std::uint64_t seal0 = merkle::seal(0, 0, V0_AUTHOR, V0_MESSAGE, 0);
    versions.push_back(VersionInfo{nullptr, V0_AUTHOR, V0_MESSAGE, 0, 0, 0, -1, 0, seal0});
}

int VersionTable::commit(const AVLNode* root, const std::string& author, const std::string& msg,
                         long long time, std::size_t liveKeys, std::size_t newNodes) {
    const VersionInfo& prev = versions.back();
    const std::uint64_t rootHash = root != nullptr ? root->hash : 0;
    const std::uint64_t seal = merkle::seal(prev.seal, rootHash, author, msg, time);
    const int parent = head();
    versions.push_back(VersionInfo{root, author, msg, time, liveKeys, newNodes, parent, rootHash, seal});
    return head();
}

bool VersionTable::exists(int v) const {
    return v >= 0 && static_cast<std::size_t>(v) < versions.size();
}

int VersionTable::head() const {
    return static_cast<int>(versions.size()) - 1;
}

const AVLNode* VersionTable::rootOf(int v) const {
    assert(exists(v) && "rootOf: version does not exist");
    return versions[static_cast<std::size_t>(v)].root;
}

const VersionInfo& VersionTable::info(int v) const {
    assert(exists(v) && "info: version does not exist");
    return versions[static_cast<std::size_t>(v)];
}

int VersionTable::atOrBefore(long long time) const {
    // Times never decrease (Clock guarantees it), so "latest version with time <= t" is an upper-bound binary search
    // over v1..vH. v0 has no real time and is never an answer (D-13: a time before v1 is an error). O(log V).
    int lo = 1, hi = head(), answer = -1;
    while (lo <= hi) {
        const int mid = lo + (hi - lo) / 2;
        if (versions[static_cast<std::size_t>(mid)].time <= time) {
            answer = mid;          // mid qualifies; a later one might too
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return answer;
}

int VersionTable::firstBrokenSeal() const {
    // Re-derive each version's root hash from its CURRENT root and recompute the seal chain. A swapped root
    // (TAMPER) or edited metadata makes that version's check fail. Node contents are re-hashed by VERIFY (T-26).
    std::uint64_t prevSeal = 0;
    for (std::size_t v = 0; v < versions.size(); ++v) {
        const VersionInfo& i = versions[v];
        const std::uint64_t currentRootHash = i.root != nullptr ? i.root->hash : 0;
        const std::uint64_t expected = merkle::seal(prevSeal, currentRootHash, i.author, i.message, i.time);
        if (currentRootHash != i.rootHash || expected != i.seal) return static_cast<int>(v);
        prevSeal = i.seal;
    }
    return -1;
}

#ifdef CHRONODB_DEMO_TOOLS
void VersionTable::forgeRootForDemo(int v, const AVLNode* forged) {
    // D-17: swap the stored root pointer WITHOUT re-sealing. No existing node is modified.
    assert(exists(v) && "forgeRootForDemo: version does not exist");
    versions[static_cast<std::size_t>(v)].root = forged;
}
#endif
