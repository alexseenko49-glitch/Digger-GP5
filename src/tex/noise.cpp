#include "tex/noise.h"
#include <cmath>

namespace tex {

float hash2(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777216.0f;
}

float valueNoise(float x, float y, int period, uint32_t seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    auto H = [&](int a, int b) {
        if (period > 0) { a = ((a % period) + period) % period; b = ((b % period) + period) % period; }
        return hash2(a, b, seed);
    };
    float a = H(xi, yi), b = H(xi + 1, yi), c = H(xi, yi + 1), d = H(xi + 1, yi + 1);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

float fbm(float x, float y, int period, int oct, uint32_t seed) {
    float s = 0, amp = 0.5f, norm = 0;
    for (int i = 0; i < oct; i++) {
        s += valueNoise(x, y, period, seed + i * 101) * amp;
        norm += amp;
        x *= 2; y *= 2; period *= 2; amp *= 0.5f;
    }
    return s / norm;
}

Color lerpColor(Color a, Color b, float t) {
    return Color{clampByte(a.r + (b.r - a.r) * t), clampByte(a.g + (b.g - a.g) * t), clampByte(a.b + (b.b - a.b) * t),
                 clampByte(a.a + (b.a - a.a) * t)};
}
Color scaleColor(Color c, float k) { return Color{clampByte(c.r * k), clampByte(c.g * k), clampByte(c.b * k), c.a}; }

}  // namespace tex
