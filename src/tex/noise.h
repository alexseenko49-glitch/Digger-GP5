// tex/noise.h — deterministic hash / value-noise / fbm helpers for CPU texture synthesis.
#pragma once
#include "raylib.h"
#include <cstdint>

namespace tex {

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.0f / 16777216.0f); }          // [0,1)
    float range(float a, float b) { return a + (b - a) * f(); }
    int irange(int a, int b) { return a + (int)(f() * (b - a + 1)); }    // inclusive
};

float hash2(int x, int y, uint32_t seed);
// tileable value noise: period in cells (texture wraps when period divides the image size)
float valueNoise(float x, float y, int period, uint32_t seed);
float fbm(float x, float y, int period, int octaves, uint32_t seed);   // ~[0,1]

// pixel helpers
Color lerpColor(Color a, Color b, float t);
Color scaleColor(Color c, float k);
inline unsigned char clampByte(float v) { return (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }

}  // namespace tex
