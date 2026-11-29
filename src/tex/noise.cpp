#include "tex/noise.h"
#include <cmath>

namespace tex {

uint32_t hashu(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    return h;
}

float hash2(int x, int y, uint32_t seed) { return (hashu(x, y, seed) & 0xFFFFFF) / 16777216.0f; }

static inline int ffloor(float v) { int i = (int)v; return (v < (float)i) ? i - 1 : i; }

float valueNoise(float x, float y, int period, uint32_t seed) {
    int xi = ffloor(x), yi = ffloor(y);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    int x0 = wrapi(xi, period), x1 = wrapi(xi + 1, period), y0 = wrapi(yi, period), y1 = wrapi(yi + 1, period);
    float a = hash2(x0, y0, seed), b = hash2(x1, y0, seed), c = hash2(x0, y1, seed), d = hash2(x1, y1, seed);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

static const float kGrad[16][2] = {
    {1, 0}, {0.9239f, 0.3827f}, {0.7071f, 0.7071f}, {0.3827f, 0.9239f}, {0, 1}, {-0.3827f, 0.9239f},
    {-0.7071f, 0.7071f}, {-0.9239f, 0.3827f}, {-1, 0}, {-0.9239f, -0.3827f}, {-0.7071f, -0.7071f},
    {-0.3827f, -0.9239f}, {0, -1}, {0.3827f, -0.9239f}, {0.7071f, -0.7071f}, {0.9239f, -0.3827f}};

float gradNoise(float x, float y, int period, uint32_t seed) {
    int xi = ffloor(x), yi = ffloor(y);
    float fx = x - xi, fy = y - yi;
    int x0 = wrapi(xi, period), x1 = wrapi(xi + 1, period), y0 = wrapi(yi, period), y1 = wrapi(yi + 1, period);
    auto g = [&](int cx, int cy, float dx, float dy) {
        const float* gr = kGrad[hashu(cx, cy, seed) & 15];
        return gr[0] * dx + gr[1] * dy;
    };
    float n00 = g(x0, y0, fx, fy), n10 = g(x1, y0, fx - 1, fy), n01 = g(x0, y1, fx, fy - 1), n11 = g(x1, y1, fx - 1, fy - 1);
    float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    float nx0 = n00 + (n10 - n00) * u, nx1 = n01 + (n11 - n01) * u;
    return 0.5f + (nx0 + (nx1 - nx0) * v) * 0.75f;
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

float fbmG(float x, float y, int period, int oct, uint32_t seed, float gain) {
    float s = 0, amp = 1, norm = 0;
    for (int i = 0; i < oct; i++) {
        s += (gradNoise(x, y, period, seed + i * 7919u) - 0.5f) * amp;
        norm += amp;
        x *= 2; y *= 2; period *= 2; amp *= gain;
    }
    return 0.5f + s / norm * 1.6f;
}

float ridged(float x, float y, int period, int oct, uint32_t seed) {
    float s = 0, amp = 1, norm = 0;
    for (int i = 0; i < oct; i++) {
        float n = 1 - fabsf((gradNoise(x, y, period, seed + i * 131u) - 0.5f) * 2.4f);
        s += n * n * amp;
        norm += amp;
        x *= 2; y *= 2; period *= 2; amp *= 0.5f;
    }
    return s / norm;
}

Voronoi voronoi(float x, float y, int period, uint32_t seed, float jitter) {
    int xi = ffloor(x), yi = ffloor(y);
    Voronoi r{1e9f, 1e9f, 0, 0, 0};
    for (int j = -1; j <= 1; j++)
        for (int i = -1; i <= 1; i++) {
            int cx = xi + i, cy = yi + j;
            int wx = wrapi(cx, period), wy = wrapi(cy, period);
            uint32_t h = hashu(wx, wy, seed);
            float ox = 0.5f + jitter * (((h & 0xFFFF) / 65535.0f) - 0.5f);
            float oy = 0.5f + jitter * ((((h >> 16) & 0xFFFF) / 65535.0f) - 0.5f);
            float px = cx + ox, py = cy + oy;
            float dx = px - x, dy = py - y, d = sqrtf(dx * dx + dy * dy);
            if (d < r.f1) {
                r.f2 = r.f1;
                r.f1 = d;
                r.id = h;
                r.px = px;
                r.py = py;
            } else if (d < r.f2) {
                r.f2 = d;
            }
        }
    return r;
}

Color lerpColor(Color a, Color b, float t) {
    return Color{clampByte(a.r + (b.r - a.r) * t), clampByte(a.g + (b.g - a.g) * t), clampByte(a.b + (b.b - a.b) * t),
                 clampByte(a.a + (b.a - a.a) * t)};
}
Color scaleColor(Color c, float k) { return Color{clampByte(c.r * k), clampByte(c.g * k), clampByte(c.b * k), c.a}; }

}  // namespace tex
