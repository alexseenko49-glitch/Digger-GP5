// gfx/weather.h — cheap particle effects drawn at the end of the main HDR pass:
// rain streaks + ground splashes (outdoors), lit dust motes (shelters, `setDust`), glow sprites
// for street lamps at night and car headlight flares. All camera-facing quads through rlgl's
// batch with the renderer's particle shader (additive, depth-tested, no depth writes).
#pragma once
#include "gfx/lighting.h"
#include "raylib.h"

namespace gfx {

struct WeatherCtx {
    const Camera3D& cam;
    const LightEnv& lin;     // linearised lighting (renderer internal copy)
    const LightEnv& raw;     // as given by gameplay
    float time;
    Shader shader;           // particle shader
    int quality;
    bool outdoor, shelter;
};

void weatherInit();
void weatherShutdown();
void weatherDraw(const WeatherCtx& c);
void setDust(bool on);   // gameplay toggles dust (shelters)

}  // namespace gfx
