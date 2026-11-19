#include "chronodb/HashTable.h"

HashTable::HashTable() {
    // TODO(Shivam, T-08): allocate the initial buckets (D-10).
}

HashTable::~HashTable() {
    // TODO(Shivam, T-08): free every chain node and the bucket array (AC-12).
}

void HashTable::put(const std::string& key, const std::string& val) {
    // TODO(Shivam, T-08): FNV-1a hash -> bucket; overwrite if present, else add to the chain;
    // double + rehash when load factor would exceed 0.75 (D-10, TRD §5.5).
    (void)key; (void)val;
}

bool HashTable::get(const std::string& key, std::string& out) const {
    // TODO(Shivam, T-08): search the key's chain.
    (void)key; (void)out;
    return false;
}

bool HashTable::erase(const std::string& key) {
    // TODO(Shivam, T-08): unlink the entry from its chain; false if absent.
    (void)key;
    return false;
}

void HashTable::clear() {
    // TODO(Shivam, T-08): remove every entry (used if D-05 chooses "rebuild on ROLLBACK").
}

std::size_t HashTable::size() const {
    // TODO(Shivam, T-08): number of stored keys.
    return 0;
}

double HashTable::loadFactor() const {
    // TODO(Shivam, T-08): size / bucket count.
    return 0.0;
}
