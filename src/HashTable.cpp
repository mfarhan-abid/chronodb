#include "chronodb/HashTable.h"

#include "chronodb/Merkle.h"

// Task T-09 (FR-02, D-10, TRD §5.6).
// Separate chaining: an array of buckets, each the head of a singly linked list of entries.
//   - Hash: FNV-1a 64 of the key, masked to the bucket count (always a power of two, so "& (n-1)" == "% n").
//   - New keys go to the FRONT of their chain: O(1).
//   - When an insert would push the load factor (entries / buckets) above 0.75, the bucket count doubles and every
//     entry is re-linked into its new bucket. Each resize is O(n) but happens after n/2 inserts, so put stays
//     O(1) amortised on average.
//   - Worst case O(n): if every key landed in one bucket, a lookup walks a chain of n entries.

namespace {
const std::size_t INITIAL_BUCKETS = 8;
const double MAX_LOAD = 0.75;
}  // namespace

HashTable::HashTable() : buckets(new Entry*[INITIAL_BUCKETS]()), nBuckets(INITIAL_BUCKETS), count(0) {}

HashTable::~HashTable() {
    clear();
    delete[] buckets;
}

std::size_t HashTable::indexOf(const std::string& k) const {
    return static_cast<std::size_t>(merkle::fnv1a(k)) & (nBuckets - 1);
}

void HashTable::grow() {
    const std::size_t newCount = nBuckets * 2;
    Entry** fresh = new Entry*[newCount]();
    for (std::size_t b = 0; b < nBuckets; ++b) {
        Entry* e = buckets[b];
        while (e != nullptr) {
            Entry* next = e->next;
            const std::size_t i = static_cast<std::size_t>(merkle::fnv1a(e->key)) & (newCount - 1);
            e->next = fresh[i];                 // move the existing entry; no key or value is copied
            fresh[i] = e;
            e = next;
        }
    }
    delete[] buckets;
    buckets = fresh;
    nBuckets = newCount;
}

void HashTable::put(const std::string& k, const std::string& v) {
    for (Entry* e = buckets[indexOf(k)]; e != nullptr; e = e->next) {
        if (e->key == k) {                      // existing key: overwrite in place (not a node of the tree)
            e->value = v;
            return;
        }
    }
    if (static_cast<double>(count + 1) > MAX_LOAD * static_cast<double>(nBuckets)) grow();
    const std::size_t i = indexOf(k);
    buckets[i] = new Entry{k, v, buckets[i]};
    ++count;
}

bool HashTable::get(const std::string& k, std::string& out) const {
    for (const Entry* e = buckets[indexOf(k)]; e != nullptr; e = e->next) {
        if (e->key == k) {
            out = e->value;
            return true;
        }
    }
    return false;
}

bool HashTable::erase(const std::string& k) {
    Entry** link = &buckets[indexOf(k)];        // the pointer that points at the current entry
    while (*link != nullptr) {
        if ((*link)->key == k) {
            Entry* dead = *link;
            *link = dead->next;                 // unlink (works for the head and the middle of a chain)
            delete dead;
            --count;
            return true;
        }
        link = &(*link)->next;
    }
    return false;
}

void HashTable::clear() {
    for (std::size_t b = 0; b < nBuckets; ++b) {
        Entry* e = buckets[b];
        while (e != nullptr) {
            Entry* next = e->next;
            delete e;
            e = next;
        }
        buckets[b] = nullptr;
    }
    count = 0;                                  // the bucket array keeps its size
}

std::size_t HashTable::size() const {
    return count;
}

std::size_t HashTable::bucketCount() const {
    return nBuckets;
}

double HashTable::loadFactor() const {
    return static_cast<double>(count) / static_cast<double>(nBuckets);
}

std::size_t HashTable::longestChain() const {
    std::size_t longest = 0;
    for (std::size_t b = 0; b < nBuckets; ++b) {
        const std::size_t len = chainLength(b);
        if (len > longest) longest = len;
    }
    return longest;
}

std::size_t HashTable::chainLength(std::size_t bucket) const {
    std::size_t len = 0;
    if (bucket >= nBuckets) return 0;
    for (const Entry* e = buckets[bucket]; e != nullptr; e = e->next) ++len;
    return len;
}

void HashTable::bucketKeys(std::size_t bucket, DynamicArray<std::string>& out) const {
    if (bucket >= nBuckets) return;
    for (const Entry* e = buckets[bucket]; e != nullptr; e = e->next) out.push_back(e->key);
}
