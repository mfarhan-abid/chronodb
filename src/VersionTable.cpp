#include "chronodb/VersionTable.h"

VersionTable::VersionTable() {
    // TODO(Shivam, T-07): create v0 = {nullptr, "system", "empty database", now} (TRD §5.4).
}

int VersionTable::commit(const AVLNode* root, const std::string& author, const std::string& msg) {
    // TODO(Shivam, T-07): append {root, author, msg, timestamp (D-11)} and return the new id.
    (void)root; (void)author; (void)msg;
    return 0;
}

bool VersionTable::exists(int v) const {
    // TODO(Shivam, T-07): 0 <= v <= head(); handles negative and too-large ids.
    (void)v;
    return false;
}

const AVLNode* VersionTable::rootOf(int v) const {
    // TODO(Shivam, T-07): return the stored root (assert exists(v) in Debug).
    (void)v;
    return nullptr;
}

const VersionInfo& VersionTable::info(int v) const {
    // TODO(Shivam, T-07): return the stored entry (assert exists(v)). Remove the placeholder.
    (void)v;
    static const VersionInfo placeholder{nullptr, "", "", 0};
    return placeholder;
}

int VersionTable::head() const {
    // TODO(Shivam, T-07): id of the latest version (number of versions - 1).
    return 0;
}
