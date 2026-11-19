#pragma once
// VersionTable — array of versions v0..vH: root pointer + author, message, timestamp.
// Owner: Shivam (T-07). Contract: TRD §5.4.

#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/DynamicArray.h"

struct VersionInfo {
    const AVLNode* root;
    std::string author;
    std::string message;
    long long timestamp;     // seconds since epoch (D-11)
};

class VersionTable {
public:
    /// Creates v0: the empty database (root = nullptr, author "system"). O(1).
    VersionTable();

    /// Appends a new version and returns its id. Amortised O(1).
    int commit(const AVLNode* root, const std::string& author, const std::string& msg);

    /// True if version v exists (0 <= v <= head()). O(1).
    bool exists(int v) const;

    /// Root of version v (precondition: exists(v)). O(1).
    const AVLNode* rootOf(int v) const;

    /// Metadata of version v (precondition: exists(v)). O(1).
    const VersionInfo& info(int v) const;

    /// Id of the latest version. O(1).
    int head() const;

private:
    // TODO(Shivam, T-07): storage for the versions, e.g. our DynamicArray<VersionInfo>.
};
