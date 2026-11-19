#pragma once
// ChangeLog — per-key list of change events, used by HISTORY and BLAME (D-09).
// Owner: Shivam (T-13). Contract: TRD §5.6.

#include <string>

#include "chronodb/DynamicArray.h"

struct ChangeEvent {
    int version;
    std::string value;
    bool deleted;
    std::string cause;           // SET / DEL / ROLLBACK / UNDO / REDO
};

class ChangeLog {
public:
    /// Creates an empty log. O(1).
    ChangeLog();

    /// Frees all events. O(total events).
    ~ChangeLog();

    ChangeLog(const ChangeLog&) = delete;            // owns memory: copying disabled (rule of three)
    ChangeLog& operator=(const ChangeLog&) = delete;

    /// Appends ev to key's list. O(1) average (key lookup + append).
    void record(const std::string& key, const ChangeEvent& ev);

    /// Appends every event of key to out, oldest first. O(c), c = changes of key.
    void history(const std::string& key, DynamicArray<ChangeEvent>& out) const;

    /// out = latest event of key (BLAME); false if none. O(1) average.
    bool last(const std::string& key, ChangeEvent& out) const;

private:
    // TODO(Shivam, T-13): key -> event list storage (a HashTable-like structure of DynamicArray<ChangeEvent>).
};
