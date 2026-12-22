// Owen-scrambled (0,2) sequence with per-dimension index shuffling (after Burley 2020, "Practical Hash-based Owen Scrambling").
#pragma once
#include "../core/math.h"
HD uint32_t rev32(uint32_t x) {
    x = (x >> 16) | (x << 16);
    x = ((x & 0x00ff00ffu) << 8) | ((x & 0xff00ff00u) >> 8);
    x = ((x & 0x0f0f0f0fu) << 4) | ((x & 0xf0f0f0f0u) >> 4);
    x = ((x & 0x33333333u) << 2) | ((x & 0xccccccccu) >> 2);
    return ((x & 0x55555555u) << 1) | ((x & 0xaaaaaaaau) >> 1);
}
HD uint32_t lkhash(uint32_t x, uint32_t s) { x += s; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; return x; }
struct Smp {
    uint32_t seed, idx, dim;
    HD vec2 d2() {
        uint32_t s = hash2(seed, dim++);
        uint32_t i = rev32(lkhash(rev32(idx), s)) & 4095u;
        uint32_t a = rev32(i), b = 0;
        for (uint32_t v = 0x80000000u, k = i; k; k >>= 1, v ^= v >> 1) if (k & 1) b ^= v;
        a = rev32(lkhash(rev32(a), s * 0x9e3779b9u + 1u)); b = rev32(lkhash(rev32(b), s * 0x85ebca6bu + 7u));
        return {fminf2(a * 2.3283064e-10f, .99999994f), fminf2(b * 2.3283064e-10f, .99999994f)};
    }
    HD float d1() { return d2().x; }
};
