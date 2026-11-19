#pragma once
// Merkle hashing: FNV-1a 64, node hashes and version seals (FR-25, D-12).
// Owner: Shivam (T-03). Contract: TRD §5.2.
// Honest limit: FNV-1a is NOT cryptographic. VERIFY is "tamper-evident", never "secure".

#include <cstdint>
#include <string>

namespace merkle {

/// 64-bit FNV offset basis. (TRD §5.2 printed 1469598103934665603, which drops the final digit; fixed at T-00.)
const std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;

/// FNV-1a 64 of bytes, starting from seed: for each byte, XOR then multiply by the FNV prime. O(L).
std::uint64_t fnv1a(const std::string& bytes, std::uint64_t seed = FNV_OFFSET_BASIS);

/// Merkle hash of one node from its fields and its children's hashes (missing child = 0). O(L).
std::uint64_t nodeHash(const std::string& key, const std::string& value, bool deleted,
                       std::uint64_t leftHash, std::uint64_t rightHash);

/// Version seal = H(previous seal, root hash, author, message, time). O(L).
std::uint64_t seal(std::uint64_t prevSeal, std::uint64_t rootHash, const std::string& author,
                   const std::string& message, long long time);

}  // namespace merkle
