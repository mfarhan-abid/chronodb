#include "chronodb/VersionTable.h"

VersionTable::VersionTable() {
    // TODO(Shivam, T-08): create v0 = empty, author "system", seal = merkle::seal(0, 0, ...) (TRD §5.5).
}

int VersionTable::commit(const AVLNode* root, const std::string& author, const std::string& msg,
                         long long time, std::size_t liveKeys, std::size_t newNodes) {
    // TODO(Shivam, T-08): append a VersionInfo; rootHash = root's hash (0 if empty); seal chained to the previous seal.
    (void)root; (void)author; (void)msg; (void)time; (void)liveKeys; (void)newNodes;
    return 0;
}

bool VersionTable::exists(int v) const {
    // TODO(Shivam, T-08): 0 <= v <= head().
    (void)v;
    return false;
}

int VersionTable::head() const {
    // TODO(Shivam, T-08): id of the latest version.
    return 0;
}

const AVLNode* VersionTable::rootOf(int v) const {
    // TODO(Shivam, T-08): stored root (assert exists(v)).
    (void)v;
    return nullptr;
}

const VersionInfo& VersionTable::info(int v) const {
    // TODO(Shivam, T-08): stored entry (assert exists(v)). Remove the placeholder.
    (void)v;
    static const VersionInfo placeholder{nullptr, "", "", 0, 0, 0, -1, 0, 0};
    return placeholder;
}

int VersionTable::atOrBefore(long long time) const {
    // TODO(Shivam, T-08): upper-bound binary search over the (non-decreasing) times; -1 if before v1 (D-13, AC-20).
    (void)time;
    return -1;
}

int VersionTable::firstBrokenSeal() const {
    // TODO(Shivam, T-08/T-26): recompute each seal from the stored fields and the root's hash; first mismatch or -1.
    return -1;
}

#ifdef CHRONODB_DEMO_TOOLS
void VersionTable::forgeRootForDemo(int v, const AVLNode* forged) {
    // TODO(Shivam, T-26): replace v's root WITHOUT re-sealing (D-17). Never modify an existing node.
    (void)v; (void)forged;
}
#endif
