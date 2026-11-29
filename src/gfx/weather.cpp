#include "gfx/weather.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace gfx {

static std::vector<Vector3> g_rain, g_dust;
static bool g_dustOn = false;
static Texture2D g_dot{}, g_ring{}, g_streak{};

static float frand(unsigned& s) { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; }
static float hash1(float x) { float s = sinf(x * 91.345f) * 47453.5453f; return s - floorf(s); }

static Texture2D makeTex(int w, int h, float (*f)(float, float)) {
    Image img = GenImageColor(w, h, BLANK);
    Color* px = (Color*)img.data;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float u = (x + 0.5f) / w * 2 - 1, v = (y + 0.5f) / h * 2 - 1;
            float a = std::clamp(f(u, v), 0.0f, 1.0f);
            px[y * w + x] = Color{255, 255, 255, (unsigned char)(a * 255)};
        }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    return t;
}

void weatherInit() {
    unsigned s = 12345;
    g_rain.resize(1600);
    for (auto& p : g_rain) p = {frand(s) * 36 - 18, frand(s) * 20, frand(s) * 36 - 18};
    g_dust.resize(600);
    for (auto& p : g_dust) p = {frand(s) * 14 - 7, frand(s) * 6 - 3, frand(s) * 14 - 7};
    g_dot = makeTex(32, 32, [](float u, float v) { float r = sqrtf(u * u + v * v); float a = 1 - r; return a * a * (0.6f + 0.4f * a); });
    g_ring = makeTex(32, 32, [](float u, float v) { float r = sqrtf(u * u + v * v); float d = fabsf(r - 0.75f); return std::max(0.0f, 1 - d * 6) * (r < 1 ? 1.0f : 0.0f); });
    g_streak = makeTex(8, 64, [](float u, float v) { float a = 1 - fabsf(u); float t = 1 - fabsf(v); return a * a * sqrtf(std::max(t, 0.0f)); });
}
void weatherShutdown() {
    g_rain.clear();
    g_dust.clear();
    for (Texture2D* t : {&g_dot, &g_ring, &g_streak}) if (t->id) UnloadTexture(*t);
    g_dot = g_ring = g_streak = Texture2D{};
}
void setDust(bool on) { g_dustOn = on; }

static float wrap(float v, float c, float r) { return c + fmodf(fmodf(v - c + r / 2, r) + r, r) - r / 2; }

// Light (linear rgb) arriving at p from the lit environment, used to colour particles.
static Vector3 lightAt(const LightEnv& L, Vector3 p, float ambientK) {
    Vector3 c = Vector3Scale(Vector3Add(L.skyAmbient, L.groundAmbient), 0.5f * ambientK);
    for (auto& pl : L.points) {
        float d = Vector3Distance(p, pl.pos);
        if (d > pl.range) continue;
        float x = d / pl.range;
        float w = std::max(0.0f, 1 - x * x * x * x);
        c = Vector3Add(c, Vector3Scale(pl.color, pl.intensity * w * w / (1 + 16 * x * x)));
    }
    auto spot = [&](const SpotLight& s) {
        Vector3 lv = Vector3Subtract(p, s.pos);
        float d = Vector3Length(lv);
        if (d > s.range || d < 1e-3f) return;
        float cd = Vector3DotProduct(Vector3Scale(lv, 1 / d), Vector3Normalize(s.dir));
        float t = std::clamp((cd - s.outerCos) / std::max(1e-3f, s.innerCos - s.outerCos), 0.0f, 1.0f);
        float cone = t * t * (3 - 2 * t);
        float w = std::max(0.0f, 1 - d / s.range);
        c = Vector3Add(c, Vector3Scale(s.color, s.intensity * cone * w * w / (1 + 0.08f * d * d) * 3));
    };
    if (L.flashlight.on) spot(L.flashlight);
    for (auto& s : L.spots) spot(s);
    return c;
}

// linear -> sRGB 8-bit vertex colour after dividing by the batch intensity
static void color(Vector3 c, float inten, float a) {
    auto e = [&](float v) { return (unsigned char)(powf(std::clamp(v / inten, 0.0f, 1.0f), 1 / 2.2f) * 255); };
    rlColor4ub(e(c.x), e(c.y), e(c.z), (unsigned char)(std::clamp(a, 0.0f, 1.0f) * 255));
}

static void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d) {
    rlTexCoord2f(0, 0); rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(0, 1); rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(1, 1); rlVertex3f(c.x, c.y, c.z);
    rlTexCoord2f(1, 0); rlVertex3f(d.x, d.y, d.z);
}

static void billboard(const Camera3D& cam, Vector3 p, float size, Vector3 col, float inten, float a) {
    Vector3 f = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    Vector3 r = Vector3Normalize(Vector3CrossProduct(f, cam.up));
    Vector3 u = Vector3CrossProduct(r, f);
    r = Vector3Scale(r, size);
    u = Vector3Scale(u, size);
    color(col, inten, a);
    quad(Vector3Subtract(Vector3Subtract(p, r), u), Vector3Add(Vector3Subtract(p, r), u), Vector3Add(Vector3Add(p, r), u), Vector3Subtract(Vector3Add(p, r), u));
}

struct Batch {
    Shader sh;
    Vector3 cam;
    void begin(Texture2D tex, float inten, float fog) {
        float v[4] = {inten, fog, 0, 0};
        SetShaderValue(sh, GetShaderLocation(sh, "uPart"), v, SHADER_UNIFORM_VEC4);
        SetShaderValue(sh, GetShaderLocation(sh, "uCamPos"), &cam, SHADER_UNIFORM_VEC3);
        rlSetTexture(tex.id);
        rlBegin(RL_QUADS);
        n = 0;
    }
    void check() {
        if (++n % 256 == 0) { rlEnd(); rlSetTexture(0); rlDrawRenderBatchActive(); rlSetTexture(tex_); rlBegin(RL_QUADS); }
    }
    void end() { rlEnd(); rlSetTexture(0); rlDrawRenderBatchActive(); }
    int n = 0;
    unsigned tex_ = 0;
};

void weatherDraw(const WeatherCtx& c) {
    const Camera3D& cam = c.cam;
    const LightEnv& L = c.lin;
    Vector3 cp = cam.position;
    float t = c.time;
    rlDrawRenderBatchActive();
    BeginShaderMode(c.shader);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    Batch b{c.shader, cp};
    float fog = c.raw.fogDensity;

    // ---- rain streaks + splashes
    if (c.outdoor && c.raw.rain > 0.01f && c.raw.drawSky) {
        int maxN = c.quality == 0 ? 600 : c.quality == 1 ? 1000 : 1600;
        int n = (int)(maxN * std::min(1.0f, c.raw.rain));
        Vector3 wind = {0.14f, 0, 0.05f};
        Vector3 axis = Vector3Normalize({wind.x, -1, wind.z});
        const float inten = 4.0f;
        b.tex_ = g_streak.id;
        b.begin(g_streak, inten, fog);
        for (int i = 0; i < n; i++) {
            Vector3 p = g_rain[i];
            float fall = fmodf(p.y * 7 + t * 16.0f + i * 0.37f, 20.0f);
            float y = cp.y + 12 - fall;
            float x = wrap(p.x + fall * wind.x, cp.x, 36), z = wrap(p.z + fall * wind.z, cp.z, 36);
            Vector3 top = {x, y, z};
            float len = 0.5f + 0.25f * hash1((float)i);
            Vector3 bot = Vector3Add(top, Vector3Scale(axis, len));
            Vector3 mid = Vector3Scale(Vector3Add(top, bot), 0.5f);
            Vector3 toCam = Vector3Subtract(cp, mid);
            float dist = Vector3Length(toCam);
            if (dist < 0.4f) continue;
            Vector3 r = Vector3Scale(Vector3Normalize(Vector3CrossProduct(axis, toCam)), 0.006f + dist * 0.0008f);
            Vector3 lc = lightAt(L, mid, 0.7f);
            color(Vector3Scale(lc, 0.35f), inten, 0.55f);
            quad(Vector3Subtract(top, r), Vector3Subtract(bot, r), Vector3Add(bot, r), Vector3Add(top, r));
            b.check();
        }
        b.end();
        // splashes: short-lived rings on the ground near the camera
        int ns = (int)((c.quality == 0 ? 60 : c.quality == 1 ? 120 : 220) * std::min(1.0f, c.raw.rain));
        b.tex_ = g_ring.id;
        b.begin(g_ring, inten, fog);
        for (int i = 0; i < ns; i++) {
            float rate = 2.2f + hash1(i * 3.1f);
            float ph = t * rate + hash1(i * 7.7f);
            float cyc = floorf(ph), k = ph - cyc;
            float ang = hash1(cyc * 1.3f + i * 11.0f) * 6.2831f, rad = 0.8f + hash1(cyc * 2.1f + i) * 11.0f;
            Vector3 p = {cp.x + cosf(ang) * rad, 0.03f, cp.z + sinf(ang) * rad};
            float s = 0.03f + k * 0.13f;
            Vector3 lc = lightAt(L, p, 0.8f);
            color(Vector3Scale(lc, 0.5f), inten, (1 - k) * 0.8f);
            quad({p.x - s, p.y, p.z - s}, {p.x - s, p.y, p.z + s}, {p.x + s, p.y, p.z + s}, {p.x + s, p.y, p.z - s});
            b.check();
        }
        b.end();
    }

    // ---- dust motes (shelters): lit by the flashlight / lamps, drifting
    if (g_dustOn) {
        int n = c.quality == 0 ? 200 : c.quality == 1 ? 380 : 600;
        const float inten = 2.0f;
        b.tex_ = g_dot.id;
        b.begin(g_dot, inten, fog * 0.5f);
        for (int i = 0; i < n && i < (int)g_dust.size(); i++) {
            Vector3 p = g_dust[i];
            float x = wrap(p.x + sinf(t * 0.21f + i * 1.7f) * 0.7f + t * 0.03f, cp.x, 14);
            float y = wrap(p.y + sinf(t * 0.17f + i * 2.3f) * 0.4f - t * 0.01f, cp.y, 6);
            float z = wrap(p.z + cosf(t * 0.19f + i * 0.9f) * 0.7f, cp.z, 14);
            Vector3 q = {x, y, z};
            float d = Vector3Distance(q, cp);
            if (d < 0.25f) continue;
            Vector3 lc = lightAt(L, q, 0.4f);
            float tw = 0.6f + 0.4f * sinf(t * 2.0f + i);
            float size = (0.006f + 0.008f * hash1(i * 5.3f)) * (1 + d * 0.05f);
            billboard(cam, q, size, Vector3Scale(lc, 0.9f * tw), inten, 0.8f);
            b.check();
        }
        b.end();
    }

    // ---- lamp glow sprites (outdoor night) and headlight flares
    {
        const float inten = 8.0f;
        b.tex_ = g_dot.id;
        b.begin(g_dot, inten, fog * 0.4f);
        if (c.outdoor && c.raw.night > 0.3f) {
            for (auto& pl : L.points) {
                if (!pl.halo) continue;
                Vector3 toCam = Vector3Normalize(Vector3Subtract(cp, pl.pos));
                Vector3 p = Vector3Add(pl.pos, Vector3Scale(toCam, 0.35f));
                float d = Vector3Distance(p, cp);
                Vector3 col = Vector3Scale(pl.color, pl.intensity * 0.5f);
                billboard(cam, p, 0.45f + d * 0.012f, col, inten, 0.6f);
                billboard(cam, p, 0.12f + d * 0.003f, Vector3Scale(col, 3.0f), inten, 1.0f);
                b.check();
            }
        }
        for (auto& s : L.spots) {
            if (!s.flare) continue;
            Vector3 toCam = Vector3Subtract(cp, s.pos);
            float d = Vector3Length(toCam);
            if (d < 0.5f) continue;
            float facing = std::max(0.0f, Vector3DotProduct(Vector3Scale(toCam, 1 / d), Vector3Normalize(s.dir)));
            Vector3 col = Vector3Scale(s.color, s.intensity * (0.15f + 0.85f * facing * facing));
            billboard(cam, s.pos, 0.25f + d * 0.01f, col, inten, 0.7f);
            b.check();
        }
        b.end();
    }

    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndBlendMode();
    EndShaderMode();
}

}  // namespace gfx
