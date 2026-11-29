// tex/pbr.h — PBR surface synthesis: a float "Surface" (albedo, height, roughness, metallic,
// AO, alpha) that generators paint into, baked to three RGBA8 images:
//   albedo : sRGB colour, A = opacity / material-specific mask (PanelFacade: lit windows)
//   normal : tangent-space normal (OpenGL convention, +Y up = towards v=0), A = height
//   orm    : R = ambient occlusion, G = roughness, B = metallic, A = 255   (glTF packing)
#pragma once
#include "tex/noise.h"
#include "raylib.h"
#include <cmath>
#include <functional>
#include <vector>

namespace tex {

struct PbrImages {
    Image albedo{}, normal{}, orm{};
    void unload();
};

struct Surface {
    int n = 0;
    std::vector<float> r, g, b, a, h, rough, metal, ao;
    explicit Surface(int size);
    int idx(int x, int y) const { return wrapi(y, n) * n + wrapi(x, n); }
    void setAlbedo(int i, float R, float G, float B) { r[i] = R; g[i] = G; b[i] = B; }
    void mixAlbedo(int i, float R, float G, float B, float t) {
        r[i] += (R - r[i]) * t; g[i] += (G - g[i]) * t; b[i] += (B - b[i]) * t;
    }
    void mulAlbedo(int i, float k) { r[i] *= k; g[i] *= k; b[i] *= k; }
    // run fn(x, y, i, u, v) for every pixel (rows split over the generation threads)
    void each(const std::function<void(int, int, int, float, float)>& fn);
};

struct BakeOpts {
    float normalStrength = 2.0f;   // slope multiplier (resolution independent, tuned at 512 px)
    float cavityAO = 0.6f;         // AO derived from height cavities (0 = none)
    int cavityRadius = 4;          // in px at 512
    float albedoCavity = 0.25f;    // how much of the cavity AO is also multiplied into albedo
};
PbrImages bake(Surface& s, const BakeOpts& o);

// Low-resolution helper field (bilinear, wrapping) for low-frequency layers — computing
// big stains at 1/4 resolution is 16x cheaper and indistinguishable.
struct Field {
    int n = 0;
    std::vector<float> v;
    float at(float u, float w) const;   // u,w in tile space [0,1)
};
Field lowField(int n, const std::function<float(float, float)>& f);

// Run tasks on a small thread pool (hardware threads, capped). Blocks until done.
void parallelFor(int count, const std::function<void(int)>& fn);
int threadCount();

// --- common painting helpers on a Surface ------------------------------------------
// hex colour (0xRRGGBB) to floats
struct C3 { float r, g, b; };
inline C3 hexc(unsigned h) { return {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f}; }
inline C3 mix3(C3 a, C3 b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline C3 mul3(C3 a, float k) { return {a.r * k, a.g * k, a.b * k}; }

// tile-space sampling shortcuts: u,v in [0,1), f = integer frequency (period)
inline float nG(float u, float v, int f, uint32_t s, int oct = 4, float gain = 0.5f) { return fbmG(u * f, v * f, f, oct, s, gain); }
inline float nR(float u, float v, int f, uint32_t s, int oct = 4) { return ridged(u * f, v * f, f, oct, s); }
inline Voronoi nV(float u, float v, int f, uint32_t s, float jitter = 0.9f) { return voronoi(u * f, v * f, f, s, jitter); }
// periodic distance helpers in tile space
inline float wrapd(float d) { d -= floorf(d + 0.5f); return d; }

// Wandering crack (random walk polyline with branches) accumulated into a coverage mask
// (n*n, max-blended, wrapping); then applyCracks() carves it into the surface.
void crackLine(std::vector<float>& mask, int n, Rng& r, float x, float y, float angle, int steps, float width,
               float stepPx = 1.5f, float wander = 0.35f, int branchDepth = 1);
void applyCracks(Surface& s, const std::vector<float>& mask, float depth, float darken, C3 inner = {0.35f, 0.33f, 0.3f});
// Vertical drip / water streaks: darkens albedo below random start points.
void streaks(Surface& s, Rng& r, int count, float len, float strength, C3 col, float roughDelta, float y0 = 0, float y1 = 1);

}  // namespace tex
