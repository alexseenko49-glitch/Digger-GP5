// tex/noise.h — deterministic hash / tileable noise helpers for CPU texture synthesis.
//
// Every noise takes coordinates in "cells" plus an integer `period` (in cells): the result
// wraps with that period, so sampling (u * f, v * f) with period f over u,v in [0,1) gives a
// seamlessly tiling texture. period <= 0 disables wrapping.
#pragma once
#include "raylib.h"
#include <cstdint>

namespace tex {

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed * 2654435761u + 1u : 1u) { next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.0f / 16777216.0f); }          // [0,1)
    float range(float a, float b) { return a + (b - a) * f(); }
    int irange(int a, int b) { return a + (int)(f() * (b - a + 1)); }    // inclusive
    bool chance(float p) { return f() < p; }
};

inline uint32_t hashu(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 0x8da6b343u ^ (uint32_t)y * 0xd8163841u ^ seed * 0xcb1ab31fu;
    h ^= h >> 15;
    h *= 0x2c1b3c6du;
    h ^= h >> 12;
    h *= 0x297a2d39u;
    h ^= h >> 15;
    return h;
}
inline float hash2(int x, int y, uint32_t seed) { return (hashu(x, y, seed) & 0xFFFFFF) / 16777216.0f; }   // [0,1)
inline int wrapi(int a, int p) {
    if (p <= 0) return a;
    if ((unsigned)a < (unsigned)p) return a;   // fast path (common)
    int m = a % p;
    return m < 0 ? m + p : m;
}

// tileable value noise [0,1]
float valueNoise(float x, float y, int period, uint32_t seed);
// tileable gradient (Perlin-style) noise, roughly [0,1] centred at 0.5
float gradNoise(float x, float y, int period, uint32_t seed);
// fbm of value noise (legacy) ~[0,1]
float fbm(float x, float y, int period, int octaves, uint32_t seed);
// fbm of gradient noise ~[0,1]; lacunarity 2 (period doubles each octave)
float fbmG(float x, float y, int period, int octaves, uint32_t seed, float gain = 0.5f);
// ridged multifractal of gradient noise, [0,1] (1 = ridge crest)
float ridged(float x, float y, int period, int octaves, uint32_t seed);

// tileable Worley / Voronoi. f1/f2 = distances (in cells) to the nearest/second feature point,
// id = hash of the nearest cell (stable per cell), (px,py) = nearest feature point position.
struct Voronoi {
    float f1, f2;
    uint32_t id;
    float px, py;
    float edge() const { return f2 - f1; }   // ~0 on cell borders
};
Voronoi voronoi(float x, float y, int period, uint32_t seed, float jitter = 0.9f);

// pixel helpers
Color lerpColor(Color a, Color b, float t);
Color scaleColor(Color c, float k);
inline unsigned char clampByte(float v) { return (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }

inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth01(float e0, float e1, float x) {
    float t = clamp01((x - e0) / (e1 - e0));
    return t * t * (3 - 2 * t);
}

}  // namespace tex
