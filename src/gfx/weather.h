// gfx/weather.h — cheap particle effects drawn at the end of the 3D scene:
// rain streaks (env.rain > 0, outdoors) and floating dust motes (env.fogDensity high = underground).
#pragma once
#include "gfx/lighting.h"
#include "raylib.h"

namespace gfx {

void weatherInit();
void weatherShutdown();
void weatherDraw(const Camera3D& cam, const LightEnv& env, float time);
void setDust(bool on);   // gameplay toggles dust (shelters)

}  // namespace gfx
