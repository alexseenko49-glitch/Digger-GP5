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
};

struct SpotLight {
    bool on = false;
    Vector3 pos{}, dir{0, 0, -1};
    Vector3 color{1, 0.96f, 0.86f};
    float intensity = 2.5f;
    float range = 24.0f;
    float innerCos = 0.95f, outerCos = 0.82f;
};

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
};

constexpr int kMaxPointLights = 8;

}  // namespace gfx
