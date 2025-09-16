#include "murmur3.h"

/// Bit-wise rotate `v` to the left by `r`
inline uint32_t rol(uint32_t v, uint32_t r) {
    return (v << r) | (v >> (32 - r));
}

inline uint32_t murmur3_mix(uint32_t k) {
    k *= 0xcc9e2d51;
    k = rol(k, 15);
    k *= 0x1b873593;
    return k;
}

uint32_t murmur3_64(const char* key, const size_t len, uint32_t seed) {
    uint32_t hash = seed;

    size_t left = len % 4;
    const char* end = key + (len - left);

    // Digest 32-bit chunks of data
    for (const char* ptr = key; ptr != end; ptr += 4) {
        hash ^= murmur3_mix(*(uint32_t*) ptr);
        hash = rol(hash, 13);
        hash = (hash * 5) + 0xe6546b64;
    }

    // Digest the last chunk
    uint32_t k = 0;
    for (size_t i = left; i; i--) {
        k <<= 8;
        k |= key[i - 1];
    }
    hash ^= murmur3_mix(k);

    // Finalize
    hash ^= len;
    hash ^= hash >> 16;
    hash *= 0x85ebca6b;
    hash ^= hash >> 13;
    hash *= 0xc2b2ae35;
    hash ^= hash >> 16;

    return hash;
}