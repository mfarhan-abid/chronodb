#pragma once
// ChangeLog — per-key list of change events, used by HISTORY and BLAME (D-09).
// Task T-13. Contract: TRD §5.6.

#include <cstddef>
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
    // Its own small chained hash map: key -> list of events. (HashTable maps string -> string only, so it cannot
    // hold an event list; the hashing and resizing follow the same design, D-10.)
    struct Entry {
        std::string key;
        DynamicArray<ChangeEvent> events;   // oldest first
        Entry* next;
    };

    /// The entry for key, or nullptr. O(1) average.
    Entry* find(const std::string& key) const;
    /// Doubles the bucket count and re-links every entry. O(buckets + keys).
    void grow();

    Entry** buckets = nullptr;
    std::size_t nBuckets = 0;
    std::size_t nKeys = 0;
};
