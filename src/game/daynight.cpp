// Day/night cycle (480 s per day like the original) -> gfx::LightEnv per zone kind.
#include "game/game.h"
#include <algorithm>
#include "raymath.h"
#include <cmath>

namespace game {

static Vector3 lerp3(Vector3 a, Vector3 b, float t) { return Vector3Lerp(a, b, std::clamp(t, 0.0f, 1.0f)); }
static Vector3 rgb(unsigned h) { return {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f}; }

bool Game::isNight() const {
    float s = std::sin(tod * 6.2831853f);
    return std::clamp(s * 1.6f + 0.35f, 0.0f, 1.0f) < 0.3f;
}

gfx::LightEnv Game::buildLightEnv() const {
    gfx::LightEnv e;
    const Zone* z = world.zone(zone);
    ZoneKind kind = z ? z->kind : ZoneKind::Out;
    float s = std::sin(tod * 6.2831853f);
    float day = std::clamp(s * 1.6f + 0.35f, 0.0f, 1.0f);
    float dusk = 1 - std::min(1.0f, std::fabs(s) * 4);
    // flashlight / headlamp
    int fc = lightCond();
    bool lightOn = lightWorks();
    if (kind == ZoneKind::Out) {
        Vector3 cD = rgb(0xc9d2d6), cN = rgb(0x070b18), cS = rgb(0xd8855a);
        Vector3 sky = lerp3(lerp3(cN, cD, day), cS, dusk * 0.45f);
        e.fogColor = sky;
        e.fogDensity = 0.006f + rain * 0.006f;
        e.skyHorizon = lerp3(sky, rgb(0xe8d8c0), dusk * 0.3f);
        e.skyTop = lerp3(rgb(0x02040c), rgb(0x3f6fa8), day);
        float a = tod * 6.2831853f;
        if (s > -0.15f) {
            e.sunDir = Vector3Normalize({std::cos(a) * 0.8f, std::max(0.08f, s), 0.45f});
            e.sunColor = lerp3(rgb(0xffb070), rgb(0xfff0d8), std::min(1.0f, s * 3));
            e.sunIntensity = 0.05f + 1.05f * day;
        } else {   // moonlight
            e.sunDir = Vector3Normalize({-std::cos(a) * 0.6f, -s, 0.3f});
            e.sunColor = rgb(0x8aa0d0);
            e.sunIntensity = 0.12f;
        }
        e.skyAmbient = lerp3(rgb(0x30405a), rgb(0xcfe3ff), day);
        e.groundAmbient = lerp3(rgb(0x101418), rgb(0x6a6a58), day);
        e.ambientIntensity = 0.25f + 0.5f * day;
        e.night = 1 - day;
        e.rain = rain;
        e.exposure = 1.1f + (1 - day) * 0.2f;
        if (z && e.night > 0.3f)
            for (auto& l : z->lights) e.points.push_back({l.pos, l.color, l.intensity * std::min(1.0f, (e.night - 0.3f) * 3), l.range});
    } else if (kind == ZoneKind::In) {
        e.drawSky = false;
        e.fogColor = rgb(0x20150d);
        e.fogDensity = 0.002f;
        e.sunIntensity = 0;
        e.skyAmbient = rgb(0xffe6c8);
        e.groundAmbient = rgb(0x8a7a6a);
        e.ambientIntensity = 0.55f;
        e.night = 0;
        e.exposure = 1.15f;
        if (z) e.points = z->lights;
    } else {   // dark shelter
        bool lit = (z && z->lit) || glowTimer > 0;
        e.drawSky = false;
        e.fogColor = {0, 0, 0};
        e.fogDensity = lit ? 0.012f : lightOn ? 0.03f : 0.07f;
        e.sunIntensity = 0;
        e.skyAmbient = glowTimer > 0 && !(z && z->lit) ? rgb(0x80ff90) : rgb(0xffe6c8);
        e.groundAmbient = rgb(0x403a30);
        e.ambientIntensity = lit ? 0.35f : 0.06f;
        e.night = 0;
        e.exposure = 1.2f;
        if (z && z->lit) e.points = z->lights;
    }
    bool wantSpot = lightOn && (kind == ZoneKind::Dark || (kind == ZoneKind::Out && e.night > 0.5f));
    if (wantSpot && !car.driving) {
        static const float inten[3] = {8, 6.8f, 4};   // original SpotLight intensities by condition
        Vector3 f = player.forward();
        e.flashlight.on = true;
        e.flashlight.pos = Vector3Add(player.pos, Vector3Add(Vector3Scale(f, 0.15f), {0, -0.1f, 0}));
        e.flashlight.dir = f;
        e.flashlight.intensity = inten[fc] / 2.2f * (1 + 0.22f * prog.upFlash);
        e.flashlight.range = 26 + 5.0f * prog.upFlash;
        // weak battery: dimmer beam that flickers
        if (sv.battery < 20) {
            float k = 0.45f + 0.55f * sv.battery / 20;
            float fl = std::sin(gameTime * 23) * std::sin(gameTime * 7.3f + 1.7f);
            if (fl > 0.82f - (20 - sv.battery) * 0.01f) k *= 0.25f;
            e.flashlight.intensity *= k;
        }
        e.flashlight.innerCos = std::cos(0.22f);
        e.flashlight.outerCos = std::cos(0.55f);
    }
    // car headlights at night (gfx: extra spots + lens flares)
    if (kind == ZoneKind::Out && car.body && e.night > 0.4f && car.driving) {
        Vector3 fwd = {std::cos(car.ry), -0.08f, -std::sin(car.ry)};
        Vector3 side = {std::sin(car.ry), 0, std::cos(car.ry)};
        for (float k : {-0.62f, 0.62f}) {
            gfx::SpotLight h;
            h.on = true;
            h.pos = Vector3Add(car.pos, Vector3Add(Vector3Scale({fwd.x, 0, fwd.z}, 2.15f), Vector3Add(Vector3Scale(side, k), {0, 0.72f, 0})));
            h.dir = fwd;
            h.color = {1.0f, 0.95f, 0.82f};
            h.intensity = 3.0f;
            h.range = 30;
            h.innerCos = std::cos(0.18f);
            h.outerCos = std::cos(0.42f);
            h.shadow = false;
            h.flare = true;
            e.spots.push_back(h);
        }
    }
    return e;
}

}  // namespace game
