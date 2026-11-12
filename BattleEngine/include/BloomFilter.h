#ifndef BLOOM_FILTER_H
#define BLOOM_FILTER_H

#include <vector>
#include <cstddef>
#include <cstdint>

// Bloom filter: a compact probabilistic "have I seen this before?" set.
//  - mightContain() == false -> DEFINITELY never added
//  - mightContain() == true  -> PROBABLY added (small chance of a false positive)
//  - Never gives false negatives, and uses far less memory than storing every key.
class BloomFilter {
private:
    std::vector<bool> bits;
    int numHashes;

    size_t hashWithSeed(int key, int seed) const {
        uint64_t h = static_cast<uint64_t>(key) * 0x9E3779B97F4A7C15ULL
                   + static_cast<uint64_t>(seed + 1) * 0xC2B2AE3D27D4EB4FULL;
        h ^= h >> 29;
        h *= 0xBF58476D1CE4E5B9ULL;
        h ^= h >> 32;
        return static_cast<size_t>(h % bits.size());
    }

public:
    BloomFilter(size_t numBits = 256, int hashes = 3)
        : bits(numBits, false), numHashes(hashes) {}

    void add(int key) {
        for (int i = 0; i < numHashes; i++) bits[hashWithSeed(key, i)] = true;
    }

    bool mightContain(int key) const {
        for (int i = 0; i < numHashes; i++)
            if (!bits[hashWithSeed(key, i)]) return false;
        return true;
    }

    void clear() { bits.assign(bits.size(), false); }
};

#endif // BLOOM_FILTER_H
