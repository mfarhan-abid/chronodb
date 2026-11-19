#include "chronodb/Merkle.h"

namespace merkle {

std::uint64_t fnv1a(const std::string& bytes, std::uint64_t seed) {
    // TODO(Shivam, T-03): FNV-1a 64: for each byte, h ^= byte; h *= 1099511628211 (FNV prime). Start from seed.
    // Test vector: fnv1a("") == FNV_OFFSET_BASIS (D-12, TRD §5.2).
    (void)bytes;
    return seed;
}

std::uint64_t nodeHash(const std::string& key, const std::string& value, bool deleted,
                       std::uint64_t leftHash, std::uint64_t rightHash) {
    // TODO(Shivam, T-03): combine all five fields (unambiguously: separate key and value so "ab"+"c" != "a"+"bc").
    (void)key; (void)value; (void)deleted; (void)leftHash; (void)rightHash;
    return 0;
}

std::uint64_t seal(std::uint64_t prevSeal, std::uint64_t rootHash, const std::string& author,
                   const std::string& message, long long time) {
    // TODO(Shivam, T-03): chain: hash of (prevSeal, rootHash, author, message, time) (FR-25).
    (void)prevSeal; (void)rootHash; (void)author; (void)message; (void)time;
    return 0;
}

}  // namespace merkle
