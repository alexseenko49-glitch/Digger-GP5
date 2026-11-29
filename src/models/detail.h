// models/detail.h — internal helpers shared by the model builders (not part of the public API).
#pragma once
#include "models/mesh_builder.h"
#include "gfx/material.h"
#include <cmath>
#include <vector>

namespace models::detail {

constexpr float kPi = 3.14159265f;

// small deterministic RNG (LCG) so models are reproducible per seed
struct Rng {
    unsigned s;
    explicit Rng(unsigned seed) : s(seed * 2654435761u + 0x9e3779b9u) { next(); next(); }
    unsigned next() { s = s * 1664525u + 1013904223u; return s; }
    float f() { return (next() >> 8) / 16777216.0f; }                 // [0,1)
    float range(float a, float b) { return a + (b - a) * f(); }
    int i(int a, int b) { return a + (int)(f() * (b - a + 1)) % (b - a + 1); }   // [a,b]
    bool chance(float p) { return f() < p; }
};

// Extra materials owned by src/models (registered lazily, re-registered if the registry was reset).
enum class XMat { GlassDark, GlassLit, Chrome, Rubber, Skin, Ceramic, Lamp, Count };
gfx::MatId xmat(XMat m);

// Cylinder/lathe/pipe helpers along arbitrary axes
// Axis-aligned cylinder along X / Z centred at c.
void cylX(MeshBuilder& mb, Vector3 c, float r, float len, Color col, int seg = 10, bool caps = true);
void cylZ(MeshBuilder& mb, Vector3 c, float r, float len, Color col, int seg = 10, bool caps = true);
// rounded rectangle polygon (XY), corner radius r, n segments per corner
std::vector<Vector2> roundRect(float w, float h, float r, int n = 3);
// lathe about local X / Z axis (profile x = radius, y = position along axis)
void latheX(MeshBuilder& mb, Vector3 c, const std::vector<Vector2>& prof, Color col, int seg = 16, float crease = 50);
void latheZ(MeshBuilder& mb, Vector3 c, const std::vector<Vector2>& prof, Color col, int seg = 16, float crease = 50);
// thin box between two points (rails, rods); square section s
void rod(MeshBuilder& mb, Vector3 a, Vector3 b, float s, Color col);
// irregular foliage blob (noise-displaced sphere, vertex colour variation)
void blob(MeshBuilder& mb, Vector3 c, Vector3 radii, Color col, unsigned seed, int rings = 5, int seg = 8, float noise = 0.22f);

}  // namespace models::detail
