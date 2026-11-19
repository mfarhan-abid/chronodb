#include "chronodb/ChangeLog.h"

#include "chronodb/Merkle.h"

// Task T-13 (FR-09/10, D-09): a per-key list of change events.
// HISTORY = the whole list, O(c); BLAME = the last element, O(1) average.
// (The alternative, scanning every version's tree for the key, costs O(V log n) per query.)

namespace {
const std::size_t INITIAL_BUCKETS = 16;
const double MAX_LOAD = 0.75;

std::size_t bucketOf(const std::string& key, std::size_t nBuckets) {
    return static_cast<std::size_t>(merkle::fnv1a(key)) & (nBuckets - 1);
}
}  // namespace

ChangeLog::ChangeLog() : buckets(new Entry*[INITIAL_BUCKETS]()), nBuckets(INITIAL_BUCKETS), nKeys(0) {}

ChangeLog::~ChangeLog() {
    for (std::size_t b = 0; b < nBuckets; ++b) {
        Entry* e = buckets[b];
        while (e != nullptr) {
            Entry* next = e->next;
            delete e;
            e = next;
        }
    }
    delete[] buckets;
}

ChangeLog::Entry* ChangeLog::find(const std::string& key) const {
    for (Entry* e = buckets[bucketOf(key, nBuckets)]; e != nullptr; e = e->next) {
        if (e->key == key) return e;
    }
    return nullptr;
}

void ChangeLog::grow() {
    const std::size_t newCount = nBuckets * 2;
    Entry** fresh = new Entry*[newCount]();
    for (std::size_t b = 0; b < nBuckets; ++b) {
        Entry* e = buckets[b];
        while (e != nullptr) {
            Entry* next = e->next;
            const std::size_t i = bucketOf(e->key, newCount);
            e->next = fresh[i];
            fresh[i] = e;
            e = next;
        }
    }
    delete[] buckets;
    buckets = fresh;
    nBuckets = newCount;
}

void ChangeLog::record(const std::string& key, const ChangeEvent& ev) {
    Entry* e = find(key);
    if (e == nullptr) {
        if (static_cast<double>(nKeys + 1) > MAX_LOAD * static_cast<double>(nBuckets)) grow();
        const std::size_t i = bucketOf(key, nBuckets);
        e = new Entry{key, DynamicArray<ChangeEvent>(), buckets[i]};
        buckets[i] = e;
        ++nKeys;
    }
    e->events.push_back(ev);
}

void ChangeLog::history(const std::string& key, DynamicArray<ChangeEvent>& out) const {
    const Entry* e = find(key);
    if (e == nullptr) return;
    for (std::size_t i = 0; i < e->events.size(); ++i) out.push_back(e->events[i]);
}

bool ChangeLog::last(const std::string& key, ChangeEvent& out) const {
    const Entry* e = find(key);
    if (e == nullptr || e->events.empty()) return false;
    out = e->events[e->events.size() - 1];
    return true;
}
