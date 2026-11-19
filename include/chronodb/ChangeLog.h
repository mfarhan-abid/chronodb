#pragma once
// ChangeLog — per-key list of change events, used by HISTORY and BLAME.
// Owner: Shivam (T-12). Contract: TRD §5.5. Design decision D-09 is still OPEN.

#include <string>

#include "chronodb/DynamicArray.h"

struct ChangeEvent {
    int version;
    std::string value;
    bool deleted;
};

class ChangeLog {
public:
    /// Creates an empty log. O(1).
    ChangeLog();

    /// Frees all events. O(total events).
    ~ChangeLog();

    ChangeLog(const ChangeLog&) = delete;            // owns memory: copying disabled (04_Implementation rule of three)
    ChangeLog& operator=(const ChangeLog&) = delete;

    /// Appends an event for key at version. O(1) average (key lookup + append).
    void record(const std::string& key, int version, const std::string& value, bool deleted);

    /// Appends every event of key to out, oldest first. O(c), c = changes of key.
    void history(const std::string& key, DynamicArray<ChangeEvent>& out) const;

    /// out = the latest event of key (for BLAME); false if key has no events. O(1) average.
    bool last(const std::string& key, ChangeEvent& out) const;

private:
    // TODO(Shivam, T-12): key -> event list storage (decide D-09 first).
};
