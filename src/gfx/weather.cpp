#include "gfx/weather.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <vector>

namespace gfx {

static std::vector<Vector3> g_rain, g_dust;
static bool g_dustOn = false;

static float frand(unsigned& s) { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; }

void weatherInit() {
    unsigned s = 12345;
    g_rain.resize(900);
    for (auto& p : g_rain) p = {frand(s) * 40 - 20, frand(s) * 20, frand(s) * 40 - 20};
    g_dust.resize(160);
    for (auto& p : g_dust) p = {frand(s) * 16 - 8, frand(s) * 7 - 3.5f, frand(s) * 16 - 8};
}
void weatherShutdown() { g_rain.clear(); g_dust.clear(); }
void setDust(bool on) { g_dustOn = on; }

static float wrap(float v, float c, float r) { return c + fmodf(fmodf(v - c + r / 2, r) + r, r) - r / 2; }

void weatherDraw(const Camera3D& cam, const LightEnv& env, float t) {
    Vector3 c = cam.position;
    if (env.rain > 0.01f && env.drawSky) {
        int n = (int)(g_rain.size() * std::min(1.0f, env.rain));
        unsigned char a = (unsigned char)(90 + 60 * (1 - env.night));
        rlBegin(RL_LINES);
        for (int i = 0; i < n; i++) {
            Vector3 p = g_rain[i];
            float y = c.y + 12 - fmodf(p.y * 7 + t * 18.0f + i * 0.37f, 20.0f);
            float x = wrap(p.x + t * 0.8f, c.x, 40), z = wrap(p.z, c.z, 40);
            rlColor4ub(190, 200, 215, a);
            rlVertex3f(x, y, z);
            rlColor4ub(190, 200, 215, 0);
            rlVertex3f(x - 0.03f, y + 0.55f, z);
        }
        rlEnd();
    }
    if (g_dustOn) {
        rlBegin(RL_LINES);
        for (size_t i = 0; i < g_dust.size(); i++) {
            Vector3 p = g_dust[i];
            float x = wrap(p.x + sinf(t * 0.4f + i * 1.7f) * 0.6f, c.x, 16);
            float y = wrap(p.y + sinf(t * 0.3f + i * 2.3f) * 0.4f, c.y, 7);
            float z = wrap(p.z + cosf(t * 0.35f + i * 0.9f) * 0.6f, c.z, 16);
            rlColor4ub(255, 233, 196, 120);
            rlVertex3f(x, y, z);
            rlVertex3f(x + 0.012f, y + 0.012f, z);
        }
        rlEnd();
    }
}

}  // namespace gfx
