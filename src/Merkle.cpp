#include "chronodb/Merkle.h"

// Task T-03 (FR-25, D-12).
// Design:
//   - fnv1a is the standard FNV-1a 64: for each byte, XOR it into h, then multiply by the FNV prime.
//     Passing the previous result as the seed lets us hash several pieces as one continuous stream.
//   - nodeHash and seal must be UNAMBIGUOUS: ("ab","c") and ("a","bc") must hash differently. So every string is
//     fed as <8-byte length><bytes>, and every number as exactly 8 bytes. A one-byte tag ('N' or 'S') keeps node
//     hashes and seals in separate "domains".
//   - Honest limit: FNV-1a is fast but not cryptographic. VERIFY is tamper-EVIDENT, not secure.

namespace merkle {

namespace {

const std::uint64_t FNV_PRIME = 1099511628211ULL;

// Feeds the 8 bytes of v (little-endian) into the running hash h. O(1).
std::uint64_t feedNumber(std::uint64_t h, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        h ^= static_cast<std::uint8_t>(v >> (8 * i));
        h *= FNV_PRIME;
    }
    return h;
}

// Feeds <length><bytes> of s into h, so neighbouring strings cannot run into each other. O(L).
std::uint64_t feedString(std::uint64_t h, const std::string& s) {
    return fnv1a(s, feedNumber(h, static_cast<std::uint64_t>(s.size())));
}

// Feeds a single tag byte. O(1).
std::uint64_t feedTag(std::uint64_t h, char tag) {
    h ^= static_cast<std::uint8_t>(tag);
    return h * FNV_PRIME;
}

}  // namespace

std::uint64_t fnv1a(const std::string& bytes, std::uint64_t seed) {
    std::uint64_t h = seed;
    for (const char c : bytes) {
        h ^= static_cast<std::uint8_t>(c);
        h *= FNV_PRIME;
    }
    return h;
}

std::uint64_t nodeHash(const std::string& key, const std::string& value, bool deleted,
                       std::uint64_t leftHash, std::uint64_t rightHash) {
    std::uint64_t h = feedTag(FNV_OFFSET_BASIS, 'N');
    h = feedString(h, key);
    h = feedString(h, value);
    h = feedNumber(h, deleted ? 1 : 0);
    h = feedNumber(h, leftHash);
    h = feedNumber(h, rightHash);
    return h;
}

std::uint64_t seal(std::uint64_t prevSeal, std::uint64_t rootHash, const std::string& author,
                   const std::string& message, long long time) {
    std::uint64_t h = feedTag(FNV_OFFSET_BASIS, 'S');
    h = feedNumber(h, prevSeal);
    h = feedNumber(h, rootHash);
    h = feedString(h, author);
    h = feedString(h, message);
    h = feedNumber(h, static_cast<std::uint64_t>(time));
    return h;
}

}  // namespace merkle
