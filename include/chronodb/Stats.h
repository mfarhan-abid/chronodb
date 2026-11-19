#pragma once
// StatsReport — numbers behind the STATS memory meter (FR-14, AC-26). Filled by ChronoDB::stats().
// Owner: Farhan (T-21). Contract: TRD §5.9.

#include <cstddef>

struct StatsReport {
    int versions;
    std::size_t liveKeys, nodesAllocated, copyEverythingNodes;   // copyEverything = sum of liveKeys over versions
    std::size_t hashSize, buckets, longestChain;
    double loadFactor;
};
