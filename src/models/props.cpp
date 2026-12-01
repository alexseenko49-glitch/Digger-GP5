// Street furniture and vegetation: trees (birch / linden / poplar), bushes, grass tufts, benches,
// lamps, bus stop, waste containers, playground, sport grounds, fences, hedges.
#include "models/models.h"
#include <algorithm>
#include "models/detail.h"
#include "tex/texgen.h"
#include "raymath.h"
#include <cmath>

namespace models {
using gfx::Mat;
using namespace detail;

// ----------------------------------------------------------------------------- vegetation

void grassTuft(MeshBuilder& mb, float s, unsigned seed) {
    Rng r(seed);
    mb.mat(Mat::Foliage);
    int blades = 5;
    for (int i = 0; i < blades; i++) {
        float a = r.range(0, 2 * kPi), h = r.range(0.18f, 0.38f) * s, w = 0.05f * s;
        float lean = r.range(0.05f, 0.18f) * s;
        float ca = cosf(a), sa = sinf(a);
        Vector3 b0 = {-ca * w, 0, sa * w}, b1 = {ca * w, 0, -sa * w};
        Vector3 tip = {sa * lean, h, ca * lean};
        Color c0 = hex(0x4a6a2a), c1 = hex(r.chance(0.3f) ? 0xb0b070 : 0x8ab05a);
        (void)c0;
        mb.triangle(b0, b1, tip, c1);
        mb.triangle(b1, b0, tip, shade(c1, 0.8f));
    }
}

void bush(MeshBuilder& mb, float s, unsigned seed) {
    Rng r(seed);
    mb.mat(Mat::Foliage);
    static const unsigned cols[3] = {0x5a8a46, 0x6a9a50, 0x4e7a3e};
    Color c = hex(cols[r.i(0, 2)]);
    int n = 3 + r.i(0, 1);
    for (int i = 0; i < n; i++) {
        float a = i * 2.1f + r.range(0, 1), d = r.range(0.15f, 0.35f) * s;
        float rr = r.range(0.38f, 0.55f) * s;
        blob(mb, {cosf(a) * d, rr * 0.85f, sinf(a) * d}, {rr, rr * 0.85f, rr}, shade(c, r.range(0.9f, 1.1f)), seed + i * 13, 4, 7, 0.28f);
    }
}

void tree(MeshBuilder& mb, float s, unsigned seed) {
    Rng r(seed);
    int species = (int)(seed % 3u);   // 0 birch, 1 linden, 2 poplar
    Color bark = species == 0 ? hex(0xe8e4dc) : species == 1 ? hex(0x5a4a3c) : hex(0x6a6052);
    float H = (species == 2 ? 4.2f : 3.0f) * s;   // trunk length to the crown
    float r0 = (species == 2 ? 0.2f : 0.17f) * s;
    // trunk: tapered, slightly wobbly; birch gets dark bands
    std::vector<Vector3> tp;
    std::vector<float> tr;
    std::vector<Color> tc;
    Vector3 lean = {r.range(-0.25f, 0.25f) * s, 0, r.range(-0.25f, 0.25f) * s};
    const int N = 6;
    for (int i = 0; i <= N; i++) {
        float t = (float)i / N;
        tp.push_back({lean.x * t * t + r.range(-0.04f, 0.04f) * s * (i > 0), H * 1.25f * t, lean.z * t * t + r.range(-0.04f, 0.04f) * s * (i > 0)});
        tr.push_back(r0 * (1.0f - 0.7f * t) * (i == 0 ? 1.35f : 1.0f));
        Color c = bark;
        if (species == 0 && i > 0 && i < N && r.chance(0.3f)) c = hex(0x7a746a);
        if (i == 0) c = shade(bark, species == 0 ? 0.45f : 0.8f);
        tc.push_back(c);
    }
    mb.mat(Mat::Wood);
    mb.pipeTapered(tp, tr, bark, 7, false, &tc);
    // main branches
    struct Tip { Vector3 p; float r; };
    std::vector<Tip> tips;
    int nb = species == 2 ? 4 : 5;
    for (int b = 0; b < nb; b++) {
        float t = r.range(0.45f, 0.85f);
        int k = (int)(t * N);
        Vector3 base = Vector3Lerp(tp[k], tp[std::min(k + 1, N)], t * N - k);
        float a = b * 2.4f + r.range(0, 0.8f);
        float out = (species == 2 ? 0.7f : 1.5f) * s * r.range(0.7f, 1.1f);
        float up = (species == 2 ? 1.8f : 1.2f) * s * r.range(0.8f, 1.2f);
        Vector3 mid = {base.x + cosf(a) * out * 0.5f, base.y + up * 0.55f, base.z + sinf(a) * out * 0.5f};
        Vector3 end = {base.x + cosf(a) * out, base.y + up, base.z + sinf(a) * out};
        float br = r0 * 0.38f;
        mb.pipeTapered({base, mid, end}, {br, br * 0.6f, br * 0.25f}, shade(bark, 0.92f), 5, false);
        tips.push_back({end, 1.0f});
    }
    tips.push_back({tp.back(), 1.2f});
    // crown: clustered noisy foliage blobs at the branch tips (+ a central mass)
    static const unsigned leaf[3][3] = {{0x8fb45a, 0x9cc068, 0x7aa44e}, {0x5e8a3e, 0x6a9a48, 0x557e38}, {0x6a8e44, 0x76a050, 0x5e8040}};
    mb.mat(Mat::Foliage);
    for (size_t i = 0; i < tips.size(); i++) {
        float rr = (species == 2 ? 0.8f : 1.05f) * s * tips[i].r * r.range(0.85f, 1.15f);
        Vector3 rad = species == 2 ? Vector3{rr * 0.8f, rr * 1.5f, rr * 0.8f} : Vector3{rr, rr * 0.8f, rr};
        Vector3 c = tips[i].p;
        c.y += rad.y * 0.3f;
        Color lc = shade(hex(leaf[species][i % 3]), r.range(1.0f, 1.25f));
        blob(mb, c, rad, lc, seed * 7 + (unsigned)i, 4, 8, species == 0 ? 0.34f : 0.3f);
        // a smaller satellite clump breaks up the silhouette
        if (i % 2) continue;
        float a = r.range(0, 6.28f);
        Vector3 c2 = {c.x + cosf(a) * rr * 0.75f, c.y + rr * r.range(-0.1f, 0.45f), c.z + sinf(a) * rr * 0.75f};
        blob(mb, c2, Vector3Scale(rad, 0.55f), shade(lc, 1.08f), seed * 13 + (unsigned)i, 3, 6, 0.3f);
    }
    // grass tufts at the foot
    for (int i = 0; i < 2; i++) {
        float a = r.range(0, 6.28f), d = r0 + 0.15f;
        mb.push(); mb.translate(cosf(a) * d, 0, sinf(a) * d);
        grassTuft(mb, 1.0f, seed + 101 + i);
        mb.pop();
    }
}

void hedge(MeshBuilder& mb, float len) {
    int n = std::max(2, (int)(len / 0.8f));
    unsigned seed = (unsigned)(len * 100);
    mb.mat(Mat::Foliage);
    for (int i = 0; i < n; i++) {
        float x = -len / 2 + len * (i + 0.5f) / n;
        blob(mb, {x, 0.52f, 0}, {len / n * 0.75f, 0.55f, 0.48f}, hex(i % 2 ? 0x5e8a46 : 0x66924c), seed + i * 17, 4, 6, 0.2f);
    }
}

// ----------------------------------------------------------------------------- street furniture

void bench(MeshBuilder& mb) {
    // cast-iron side frames + wooden slats (2.0 x 0.5, seat height 0.49)
    Color iron = hex(0x2a2c2e), wood = hex(0xa07a50);
    mb.mat(Mat::PaintedMetal);
    for (float x : {-0.85f, 0.85f}) {
        detail::rod(mb, {x, 0, 0.22f}, {x, 0.46f, 0.18f}, 0.05f, iron);              // front leg
        detail::rod(mb, {x, 0, -0.2f}, {x, 0.46f, -0.17f}, 0.05f, iron);             // rear leg
        detail::rod(mb, {x, 0.45f, 0.24f}, {x, 0.45f, -0.22f}, 0.05f, iron);         // seat bracket
        detail::rod(mb, {x, 0.44f, -0.2f}, {x, 0.98f, -0.32f}, 0.045f, iron);        // back support
        detail::rod(mb, {x, 0.47f, 0.24f}, {x, 0.62f, 0.2f}, 0.04f, iron);           // armrest post
        detail::rod(mb, {x, 0.64f, 0.24f}, {x, 0.66f, -0.18f}, 0.045f, iron);        // armrest
        mb.boxFaces({x, 0.015f, 0.01f}, {0.08f, 0.03f, 0.5f}, 1 | 2 | 4 | 16 | 32, iron);   // foot
    }
    mb.mat(Mat::Wood);
    for (int i = 0; i < 4; i++) mb.bevelBox({0, 0.49f, 0.18f - i * 0.12f}, {2.0f, 0.04f, 0.1f}, 0.012f, shade(wood, 0.9f + 0.05f * (i % 2)));
    for (int i = 0; i < 3; i++) {
        float t = 0.25f + i * 0.28f;
        mb.push(); mb.translate(0, 0.46f + 0.54f * t, -0.2f - 0.12f * t - 0.02f); mb.rotateX(-0.22f);
        mb.bevelBox({0, 0, 0}, {2.0f, 0.1f, 0.035f}, 0.01f, shade(wood, 0.95f));
        mb.pop();
    }
}

void streetLamp(MeshBuilder& mb, float side) {
    Color pole = hex(0x5a5e60);
    mb.mat(Mat::Concrete);
    mb.lathe({{0.0f, 0.0f}, {0.17f, 0.0f}, {0.16f, 0.5f}, {0.12f, 0.6f}, {0.1f, 5.7f}, {0.06f, 5.9f}, {0.0f, 5.9f}}, hex(0x9a988f), 8, 40);
    mb.mat(Mat::PaintedMetal);
    float z = -side;
    mb.pipe({{0, 5.5f, 0}, {0, 6.05f, z * 0.15f}, {0, 6.15f, z * 0.9f}, {0, 6.05f, z * 1.45f}}, 0.045f, pole, 6, true, 0.35f);
    // cobra-head luminaire
    mb.push(); mb.translate(0, 5.98f, z * 1.62f); mb.rotateX(z * 0.12f);
    mb.bevelBox({0, 0.03f, 0}, {0.34f, 0.12f, 0.62f}, 0.05f, hex(0x6a6e70));
    mb.mat(xmat(XMat::GlassLit));
    mb.quad({-0.13f, -0.035f, 0.25f}, {0.13f, -0.035f, 0.25f}, {0.13f, -0.035f, -0.22f}, {-0.13f, -0.035f, -0.22f}, hex(0xfff0c8));
    mb.quad({-0.13f, -0.035f, -0.22f}, {0.13f, -0.035f, -0.22f}, {0.13f, -0.035f, 0.25f}, {-0.13f, -0.035f, 0.25f}, hex(0xfff0c8));
    mb.pop();
    // service hatch on the pole
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 1.0f, 0.15f}, {0.12f, 0.3f, 0.03f}, hex(0x4a4c4e));
}

void busStop(MeshBuilder& mb) {
    Color frame = hex(0x3a5a7a), roof = hex(0xb8b8b4);
    mb.mat(Mat::PaintedMetal);
    for (float x : {-1.4f, 1.4f}) {
        mb.bevelBox({x, 1.25f, 0.6f}, {0.08f, 2.5f, 0.08f}, 0.015f, frame);
        mb.bevelBox({x, 1.25f, -0.62f}, {0.08f, 2.5f, 0.08f}, 0.015f, frame);
    }
    mb.bevelBox({0, 2.5f, -0.62f}, {2.9f, 0.08f, 0.08f}, 0.015f, frame);
    mb.bevelBox({0, 0.25f, -0.62f}, {2.9f, 0.06f, 0.06f}, 0.015f, frame);
    for (float x : {-1.4f, 1.4f}) mb.bevelBox({x, 0.25f, 0}, {0.06f, 0.06f, 1.2f}, 0.015f, frame);
    // roof: slab with fascia carrying the stop sign
    mb.mat(Mat::Concrete);
    mb.push(); mb.translate(0, 2.62f, 0); mb.rotateX(-0.05f);
    mb.bevelBox({0, 0, 0}, {3.5f, 0.14f, 1.7f}, 0.03f, roof);
    mb.pop();
    mb.mat(tex::signMaterial("ОСТАНОВКА", Color{30, 60, 120, 255}, Color{255, 255, 255, 255}, 320, 48, false));
    mb.boxLabel({0, 2.62f, 0.86f}, {2.2f, 0.18f, 0.02f}, WHITE);
    // glass back and side walls
    mb.mat(Mat::Glass);
    Color g = hex(0xb8d0dc, 80);
    mb.box({0, 1.4f, -0.62f}, {2.72f, 2.1f, 0.02f}, g);
    for (float x : {-1.4f, 1.4f}) mb.box({x, 1.4f, 0}, {0.02f, 2.1f, 1.15f}, g);
    // advertising panel on the back wall
    mb.mat(tex::signMaterial("ХЛЕБ · МОЛОКО", Color{220, 200, 60, 255}, Color{150, 40, 30, 255}, 256, 128, false));
    mb.boxLabel({0.75f, 1.55f, -0.6f}, {0.9f, 0.6f, 0.01f}, WHITE);
    mb.push();
    mb.translate(0, 0, -0.3f);
    bench(mb);
    mb.pop();
    // kerb pad
    mb.mat(Mat::Sidewalk);
    bool o = mb.worldUV(true);
    mb.box({0, 0.04f, 0}, {3.6f, 0.08f, 1.8f}, WHITE);
    mb.worldUV(o);
}

void trashBin(MeshBuilder& mb) {
    // Soviet steel waste container (tapered body, ribs, half-open lid) + a few bags
    Color c = hex(0x2f5a3a);
    mb.mat(Mat::PaintedMetal);
    mb.push(); mb.rotateY(kPi / 2);   // extrude along local Z -> world X
    std::vector<Vector2> prof = {{-0.4f, 0.12f}, {0.4f, 0.12f}, {0.52f, 1.15f}, {-0.52f, 1.15f}};
    mb.extrude(prof, -0.82f, 0.82f, c, 0.03f, 35);
    // ribs on the long sides
    for (float zz : {-0.5f, 0.0f, 0.5f})
        for (float sg : {-1.0f, 1.0f}) {
            mb.push(); mb.translate(sg * 0.47f, 0.63f, zz); mb.rotateZ(-sg * 0.115f);
            mb.box({sg * 0.02f, 0, 0}, {0.04f, 1.0f, 0.06f}, shade(c, 0.85f));
            mb.pop();
        }
    mb.pop();
    // rim, feet, trunnions
    mb.mat(Mat::RustMetal);
    mb.box({0, 1.16f, 0.53f}, {1.66f, 0.05f, 0.05f}, hex(0x4a4a3e));
    mb.box({0, 1.16f, -0.53f}, {1.66f, 0.05f, 0.05f}, hex(0x4a4a3e));
    for (float x : {-0.7f, 0.7f}) mb.box({x, 0.06f, 0}, {0.12f, 0.12f, 0.8f}, hex(0x3a3a34));
    for (float x : {-0.86f, 0.86f}) cylX(mb, {x, 0.95f, 0}, 0.06f, 0.1f, hex(0x4a4a3e), 8);
    // lids: one closed, one propped open
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({-0.42f, 1.2f, 0}, {0.84f, 0.04f, 1.12f}, 0.015f, shade(c, 0.8f));
    mb.push(); mb.translate(0.42f, 1.2f, -0.55f); mb.rotateX(-1.1f);
    mb.bevelBox({0, 0, 0.56f}, {0.84f, 0.04f, 1.12f}, 0.015f, shade(c, 0.8f));
    mb.pop();
    // trash inside + bags next to it
    mb.mat(Mat::Plain);
    blob(mb, {0.4f, 1.08f, 0.1f}, {0.35f, 0.12f, 0.3f}, hex(0x2a2a2a), 9, 3, 6, 0.3f);
    blob(mb, {1.05f, 0.22f, 0.35f}, {0.22f, 0.24f, 0.2f}, hex(0x1e1e22), 3, 4, 6, 0.25f);
    blob(mb, {1.0f, 0.18f, -0.1f}, {0.2f, 0.2f, 0.2f}, hex(0x3a4a7a), 5, 4, 6, 0.25f);
}

// ----------------------------------------------------------------------------- playground, sport

void playground(MeshBuilder& mb) {
    mb.mat(Mat::Dirt);
    bool o = mb.worldUV(true);
    mb.box({0, 0.025f, 0}, {20, 0.05f, 16}, hex(0xc89a6a));
    mb.worldUV(o);
    Color blue = hex(0x3a6aaa), red = hex(0xc83a2a), yel = hex(0xe0b030), steel = hex(0x8a8a8a);
    // swings: A-frames + beam + 2 seats on chains
    mb.mat(Mat::PaintedMetal);
    for (float s : {-1.3f, 1.3f}) {
        mb.pipe({{-6 + s, 0, -0.75f}, {-6 + s, 2.3f, 0}}, 0.04f, blue, 6, true);
        mb.pipe({{-6 + s, 0, 0.75f}, {-6 + s, 2.3f, 0}}, 0.04f, blue, 6, true);
    }
    mb.pipe({{-7.4f, 2.3f, 0}, {-4.6f, 2.3f, 0}}, 0.05f, blue, 8, true);
    for (float s : {-0.5f, 0.5f}) {
        for (float q : {-0.18f, 0.18f}) detail::rod(mb, {-6 + s + q, 2.28f, 0}, {-6 + s + q, 0.58f, 0}, 0.015f, steel);
        mb.mat(Mat::Wood);
        mb.bevelBox({-6 + s, 0.55f, 0}, {0.45f, 0.04f, 0.2f}, 0.012f, yel);
        mb.mat(Mat::PaintedMetal);
    }
    // slide: platform, ladder, chute with rails (collision x 3.7..6.3, z -2..-0.9)
    mb.bevelBox({5, 1.4f, -1.4f}, {0.9f, 0.08f, 0.9f}, 0.02f, red);
    for (float x : {4.6f, 5.4f})
        for (float z : {-1.8f, -1.0f}) mb.pipe({{x, 0, z}, {x, 2.2f, z}}, 0.035f, blue, 6, true);
    for (float x : {4.6f, 5.4f}) mb.pipe({{x, 2.2f, -1.8f}, {x, 2.2f, -1.0f}}, 0.03f, blue, 6, false);
    for (int i = 1; i < 6; i++) mb.pipe({{4.6f, i * 0.24f, -1.85f}, {5.4f, i * 0.24f, -1.85f}}, 0.022f, steel, 5, false);
    mb.push(); mb.translate(5, 0.72f, 0.15f); mb.rotateX(0.55f);
    std::vector<std::vector<Vector3>> chute;
    for (int i = 0; i <= 4; i++) {
        float z = -1.3f + 2.6f * i / 4;
        chute.push_back({{0.36f, 0.18f, z}, {0.36f, 0.0f, z}, {0.25f, -0.03f, z}, {-0.25f, -0.03f, z}, {-0.36f, 0.0f, z}, {-0.36f, 0.18f, z}});
    }
    mb.surface(chute, hex(0xd8d8d8), false, 60);
    mb.surface(chute, shade(hex(0xd8d8d8), 0.8f), false, 60, true);
    mb.pop();
    // sandbox (wooden border) at (0, 4), collision 2.6 x 2.6
    mb.mat(Mat::Wood);
    for (int i = 0; i < 4; i++) {
        mb.push(); mb.translate(0, 0, 4); mb.rotateY(i * kPi / 2);
        mb.bevelBox({0, 0.14f, 1.2f}, {2.6f, 0.26f, 0.18f}, 0.03f, hex(0xb08a5a));
        mb.pop();
    }
    mb.mat(Mat::Dirt);
    blob(mb, {0, 0.1f, 4}, {1.15f, 0.12f, 1.15f}, hex(0xf0dca0), 77, 3, 10, 0.08f);
    mb.mat(Mat::Plain);
    mb.push(); mb.translate(0.5f, 0.18f, 3.7f);
    mb.lathe({{0.0f, 0.0f}, {0.07f, 0.0f}, {0.1f, 0.16f}, {0.09f, 0.17f}}, red, 8, 50);   // toy bucket
    mb.pop();
    // climbing dome ("globe") at (-1.5, -3.5)
    mb.mat(Mat::PaintedMetal);
    {
        Vector3 c = {-1.5f, 0, -3.5f};
        const float R = 1.3f;
        for (int m = 0; m < 6; m++) {
            float a = m * kPi / 3;
            std::vector<Vector3> pts;
            for (int k = 0; k <= 6; k++) {
                float th = kPi / 2 * k / 6;
                pts.push_back({c.x + cosf(a) * R * cosf(th), R * sinf(th), c.z + sinf(a) * R * cosf(th)});
            }
            mb.pipe(pts, 0.03f, m % 2 ? red : yel, 5, false);
        }
        for (float h : {0.45f, 0.9f}) {
            float rr = sqrtf(R * R - h * h);
            mb.push(); mb.translate(c.x, h, c.z); mb.rotateX(kPi / 2);
            mb.torus({0, 0, 0}, rr, 0.028f, blue, 5, 18);
            mb.pop();
        }
    }
    // spring rider at (6, 4)
    mb.mat(Mat::PaintedMetal);
    mb.lathe({{0.0f, 0.02f}, {0.1f, 0.02f}, {0.1f, 0.4f}, {0.0f, 0.4f}}, steel, 8, 30);
    mb.push(); mb.translate(6, 0, 4);
    mb.cylinder({0, 0.2f, 0}, 0.09f, 0.09f, 0.4f, steel, 8);
    blob(mb, {0, 0.62f, 0}, {0.22f, 0.22f, 0.45f}, red, 5, 4, 8, 0.05f);
    mb.cylinder({0, 0.85f, 0.25f}, 0.08f, 0.1f, 0.3f, red, 8);
    mb.pop();
}

void sportsField(MeshBuilder& mb) {
    mb.mat(Mat::Grass);
    bool o = mb.worldUV(true);
    mb.box({0, 0.02f, 0}, {40, 0.04f, 16}, hex(0xa8d898));
    mb.worldUV(o);
    mb.mat(Mat::Plain);
    Color w = hex(0xeeeeee);
    mb.box({0, 0.045f, 0}, {0.12f, 0.01f, 16}, w);
    mb.box({0, 0.045f, -7.9f}, {40, 0.01f, 0.12f}, w);
    mb.box({0, 0.045f, 7.9f}, {40, 0.01f, 0.12f}, w);
    mb.push(); mb.translate(0, 0.045f, 0); mb.rotateX(kPi / 2);
    mb.torus({0, 0, 0}, 2.5f, 0.06f, w, 3, 32);
    mb.pop();
    mb.mat(Mat::PaintedMetal);
    for (float s : {-1.0f, 1.0f}) {
        float gx = s * 19.5f;
        mb.mat(Mat::Plain);
        mb.box({s * 19.9f, 0.045f, 0}, {0.12f, 0.01f, 16}, w);
        mb.mat(Mat::PaintedMetal);
        // goal frame (posts at z ±1.8 as before) + back frame + net
        mb.pipe({{gx, 0, -1.8f}, {gx, 2.4f, -1.8f}, {gx, 2.4f, 1.8f}, {gx, 0, 1.8f}}, 0.05f, w, 8, true, 0.08f);
        float bx = gx + s * 1.0f;
        mb.pipe({{gx, 2.4f, -1.8f}, {bx, 1.6f, -1.8f}, {bx, 0, -1.8f}}, 0.025f, w, 5, false);
        mb.pipe({{gx, 2.4f, 1.8f}, {bx, 1.6f, 1.8f}, {bx, 0, 1.8f}}, 0.025f, w, 5, false);
        mb.pipe({{bx, 0.02f, -1.8f}, {bx, 0.02f, 1.8f}}, 0.025f, w, 5, false);
        mb.mat(Mat::Plain);
        Color net = hex(0xdcdcdc);
        for (int i = 1; i < 12; i++) {
            float z = -1.8f + 3.6f * i / 12;
            detail::rod(mb, {gx, 2.4f, z}, {bx, 1.6f, z}, 0.01f, net);
            detail::rod(mb, {bx, 1.6f, z}, {bx, 0, z}, 0.01f, net);
        }
        for (int i = 1; i < 5; i++) {
            float y = 1.6f * i / 5;
            detail::rod(mb, {bx, y, -1.8f}, {bx, y, 1.8f}, 0.01f, net);
        }
    }
}

void basketballCourt(MeshBuilder& mb) {
    mb.mat(Mat::Asphalt);
    bool o = mb.worldUV(true);
    mb.box({0, 0.02f, 0}, {24, 0.04f, 22}, hex(0x9ab0c8));
    mb.worldUV(o);
    mb.mat(Mat::Plain);
    mb.box({0, 0.045f, 0}, {0.12f, 0.01f, 22}, hex(0xeeeeee));
    for (float s : {-1.0f, 1.0f}) {
        float gx = s * 11;
        mb.mat(Mat::PaintedMetal);
        mb.pipe({{gx, 0, 0}, {gx, 3.0f, 0}, {gx - s * 0.35f, 3.35f, 0}}, 0.07f, hex(0x4a5a6a), 8, true, 0.3f);
        mb.bevelBox({gx - s * 0.4f, 3.25f, 0}, {0.06f, 1.0f, 1.6f}, 0.02f, hex(0xeeeeee));
        mb.mat(Mat::Plain);
        mb.box({gx - s * 0.435f, 3.05f, 0}, {0.01f, 0.4f, 0.55f}, hex(0xc83a2a));
        mb.box({gx - s * 0.44f, 3.05f, 0}, {0.012f, 0.32f, 0.45f}, hex(0xeeeeee));
        mb.mat(Mat::PaintedMetal);
        mb.push();
        mb.translate(gx - s * 0.68f, 3.0f, 0);
        mb.rotateX(1.5708f);
        mb.torus({0, 0, 0}, 0.23f, 0.018f, hex(0xff6a2a), 5, 16);
        mb.pop();
        mb.mat(Mat::Plain);
        mb.push(); mb.translate(gx - s * 0.68f, 2.62f, 0);
        mb.lathe({{0.15f, 0.0f}, {0.23f, 0.38f}}, hex(0xe8e8e8, 255), 10, 40);
        mb.lathe({{0.23f, 0.38f}, {0.15f, 0.0f}}, hex(0xc8c8c8, 255), 10, 40);
        mb.pop();
    }
}

void fenceSegment(MeshBuilder& mb, float len, Color col) {
    mb.mat(Mat::PaintedMetal);
    for (float x = -len / 2; x <= len / 2 + 0.01f; x += 2.0f) mb.bevelBox({x, 0.6f, 0}, {0.07f, 1.2f, 0.07f}, 0.01f, shade(col, 0.85f));
    mb.boxFaces({0, 1.0f, 0}, {len, 0.04f, 0.04f}, 4 | 8 | 16 | 32, col);
    mb.boxFaces({0, 0.2f, 0}, {len, 0.04f, 0.04f}, 4 | 8 | 16 | 32, col);
    for (float x = -len / 2 + 0.125f; x < len / 2; x += 0.25f) {
        mb.boxFaces({x, 0.58f, 0}, {0.025f, 1.06f, 0.025f}, 1 | 2 | 16 | 32, col);
        mb.boxFaces({x, 1.12f, 0}, {0.012f, 0.06f, 0.012f}, 1 | 2 | 16 | 32, col);
    }
}

}  // namespace models
