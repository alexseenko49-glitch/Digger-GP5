// gfx/lighting.h — lighting environment for one frame (filled by gameplay day/night code).
#pragma once
#include "raylib.h"
#include <vector>

namespace gfx {

struct PointLight {
    Vector3 pos{};
    Vector3 color{1, 0.9f, 0.7f};   // linear rgb
    float intensity = 1.0f;
    float range = 12.0f;
    float flicker = -1.0f;          // 0..1 flicker amount; < 0 = auto (some shelter lamps flicker)
    bool halo = true;               // draw a glow halo / volumetric in-scatter around it
};

struct SpotLight {
    bool on = false;
    Vector3 pos{}, dir{0, 0, -1};
    Vector3 color{1, 0.96f, 0.86f};
    float intensity = 2.5f;
    float range = 24.0f;
    float innerCos = 0.95f, outerCos = 0.82f;
    bool shadow = true;             // flashlight: spot shadow map on high quality
    bool flare = false;             // draw a lens glow at pos (headlights)
};

// Colour grading / atmosphere preset. Auto = derived (sky -> Outdoor, black fog -> Shelter,
// otherwise Interior).
enum class Grade { Auto, Outdoor, Interior, Shelter };

struct LightEnv {
    // sun / moon (direction points FROM the scene TOWARDS the light)
    Vector3 sunDir{0.5f, 0.8f, 0.3f};
    Vector3 sunColor{1.0f, 0.94f, 0.85f};
    float sunIntensity = 1.1f;
    // hemisphere ambient
    Vector3 skyAmbient{0.55f, 0.62f, 0.7f};
    Vector3 groundAmbient{0.3f, 0.3f, 0.25f};
    float ambientIntensity = 0.7f;
    // fog (exp2)
    Vector3 fogColor{0.79f, 0.82f, 0.84f};
    float fogDensity = 0.006f;
    // sky dome colours (outdoor only)
    bool drawSky = true;
    Vector3 skyTop{0.25f, 0.44f, 0.66f}, skyHorizon{0.85f, 0.86f, 0.85f};
    float night = 0.0f;          // 0 day .. 1 night (stars, lit windows)
    float exposure = 1.0f;
    float rain = 0.0f;           // 0..1 rain intensity
    std::vector<PointLight> points;   // renderer picks the nearest kMaxPointLights
    SpotLight flashlight;
    std::vector<SpotLight> spots;     // extra spots without shadows (car headlights), max 2 used
    Grade grade = Grade::Auto;
    // all colours above are authored in sRGB (0..1); the renderer linearises them.
};

constexpr int kMaxPointLights = 8;

// Local participating-media volume (gas clouds, smoke): an axis-aligned box filled with
// noise-animated fog, ray-marched in the half-res volumetric pass against the scene depth
// (soft where it meets geometry), lit by ambient + flashlight + lamps, absorbs what is behind.
struct FogVolume {
    Vector3 center{};
    Vector3 size{4, 3, 4};
    Vector3 color{0.55f, 0.75f, 0.25f};   // scattering albedo (sRGB)
    float density = 0.28f;               // extinction per metre at the dense bottom
    float glow = 0.02f;                  // faint self-illumination (keeps it readable in the dark)
    float noiseScale = 1.0f;
};
constexpr int kMaxFogVolumes = 4;

}  // namespace gfx
