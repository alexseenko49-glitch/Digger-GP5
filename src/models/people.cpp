// Residents, shop clerks, grannies, police, diggers: articulated low-poly humanoids.
// Body (pelvis/torso/neck/head) + thigh/shin + upper arm/forearm meshes with pivots, posed by
// animatePerson() (walk cycle with knee/elbow bend, arm wave).
#include "models/models.h"
#include <functional>
#include <algorithm>
#include "models/detail.h"
#include "raymath.h"
#include <cmath>

namespace models {
using gfx::Mat;
using namespace detail;

namespace {

// proportions (metres)
constexpr float kHipY = 0.92f, kThigh = 0.44f, kShin = 0.42f;
constexpr float kShoulderY = 1.43f, kUpper = 0.28f, kFore = 0.25f;
constexpr float kHipX = 0.09f, kShoulderX = 0.19f;

struct Look {
    Color skin, hair, shirt, pants, shoes;
    bool skirt = false, longHair = false, bald = false, beard = false, jacket = false;
    float build = 1.0f;   // shoulder/waist width multiplier
};

Look makeLook(const PersonStyle& st) {
    Rng r(st.seed ? st.seed : (unsigned)(st.shirt.r * 131 + st.shirt.g * 31 + st.shirt.b * 7 + st.pants.r + (st.female ? 999 : 0)));
    static const unsigned skins[4] = {0xe3b896, 0xd8a882, 0xf0c8a8, 0xc89470};
    static const unsigned hairs[5] = {0x2a1a10, 0x4a2a14, 0x6a4a2a, 0x1a1a1a, 0x8a7a6a};
    Look L;
    L.skin = hex(skins[r.i(0, 3)]);
    L.hair = st.granny ? hex(0xb8b4ac) : hex(hairs[r.i(0, 4)]);
    L.shirt = st.shirt;
    L.pants = st.granny ? hex(0x4a3a4a) : st.pants;
    L.shoes = hex(r.chance(0.5f) ? 0x1a1a1a : 0x3a2a1e);
    L.skirt = st.granny || (st.female && r.chance(0.5f));
    L.longHair = st.female && !st.granny;
    L.bald = !st.female && !st.cop && r.chance(0.15f);
    L.beard = !st.female && !st.cop && !st.granny && r.chance(0.2f);
    L.jacket = st.cop || st.digger || r.chance(0.35f);
    L.build = st.female ? 0.9f : st.granny ? 0.95f : r.range(0.95f, 1.1f);
    return L;
}

std::vector<Vector3> ellipse(float y, float rx, float rz, float zoff = 0, int seg = 10) {
    std::vector<Vector3> r(seg);
    for (int i = 0; i < seg; i++) {
        float a = 2 * kPi * i / seg;
        r[i] = {sinf(a) * rx, y, cosf(a) * rz + zoff};
    }
    return r;
}

// tapered limb along -Y from the pivot: radii at 0 and len, rounded ends
void limb(MeshBuilder& mb, float len, float r0, float r1, Color c, int sides = 7) {
    std::vector<Vector3> pts = {{0, r0 * 0.5f, 0}, {0, -len * 0.5f, 0}, {0, -len, 0}};
    mb.pipeTapered(pts, {r0, (r0 + r1) * 0.5f, r1}, c, sides, true);
    mb.sphere({0, 0, 0}, r0 * 0.98f, c, 4, sides);
}

void thighMesh(MeshBuilder& mb, const Look& L) {
    mb.mat(Mat::Fabric);
    limb(mb, kThigh, 0.085f * L.build, 0.06f, L.skirt ? L.pants : L.pants, 8);
}

void shinMesh(MeshBuilder& mb, const Look& L, bool bareLeg) {
    mb.mat(bareLeg ? xmat(XMat::Skin) : (gfx::MatId)Mat::Fabric);
    Color c = bareLeg ? shade(L.skin, 0.9f) : L.pants;
    limb(mb, kShin, 0.058f, 0.045f, c, 7);
    // shoe
    mb.mat(Mat::Plain);
    mb.bevelBox({0, -kShin - 0.03f, 0.04f}, {0.1f, 0.075f, 0.26f}, 0.03f, L.shoes);
    mb.boxFaces({0, -kShin - 0.066f, 0.04f}, {0.105f, 0.012f, 0.27f}, 63, hex(0x111111));
}

void upperArmMesh(MeshBuilder& mb, const Look& L) {
    mb.mat(Mat::Fabric);
    limb(mb, kUpper, 0.055f * L.build, 0.045f, L.shirt, 7);
}

void foreArmMesh(MeshBuilder& mb, const Look& L, const PersonStyle& st, bool right) {
    mb.mat(Mat::Fabric);
    Color sleeve = L.shirt;
    limb(mb, kFore * 0.8f, 0.046f, 0.04f, sleeve, 7);
    mb.mat(xmat(XMat::Skin));
    limb(mb, kFore, 0.035f, 0.032f, L.skin, 6);
    // hand (mitten + thumb)
    mb.push(); mb.translate(0, -kFore - 0.06f, 0.01f);
    mb.bevelBox({0, 0, 0}, {0.05f, 0.11f, 0.08f}, 0.02f, L.skin);
    mb.push(); mb.translate(right ? -0.03f : 0.03f, 0.02f, 0.03f); mb.rotateZ(right ? 0.4f : -0.4f);
    mb.bevelBox({0, 0, 0}, {0.022f, 0.06f, 0.025f}, 0.01f, L.skin);
    mb.pop();
    mb.pop();
    if (st.digger && right) {   // flashlight in the right hand
        mb.mat(Mat::PaintedMetal);
        mb.push(); mb.translate(0, -kFore - 0.06f, 0.06f); mb.rotateX(kPi / 2);
        mb.cylinder({0, 0.05f, 0}, 0.022f, 0.022f, 0.16f, hex(0x2a2a2a), 8);
        mb.cylinder({0, 0.15f, 0}, 0.032f, 0.024f, 0.05f, hex(0x3a3a3a), 8);
        mb.mat(Mat::Emissive);
        mb.cylinder({0, 0.177f, 0}, 0.028f, 0.028f, 0.004f, hex(0xfff2b8), 8);
        mb.pop();
    }
    if (st.granny && right) {   // cane
        mb.mat(Mat::Wood);
        mb.pipe({{0, -kFore - 0.08f, 0.02f}, {0, -kFore - 0.04f, 0.1f}, {0, -kFore - 0.08f, 0.14f}, {0, -kFore - 0.98f, 0.14f}}, 0.012f, hex(0x5a3a1e), 6, true, 0.03f);
    }
}

void headMesh(MeshBuilder& mb, const Look& L, const PersonStyle& st, float hy) {
    Color sk = L.skin;
    mb.mat(xmat(XMat::Skin));
    // neck
    mb.cylinder({0, hy - 0.13f, -0.005f}, 0.045f, 0.052f, 0.1f, shade(sk, 0.92f), 8, false);
    // skull + jaw
    mb.push(); mb.translate(0, hy, 0); mb.scale(0.095f, 0.118f, 0.108f);
    mb.sphere({0, 0, 0}, 1.0f, sk, 7, 12);
    mb.pop();
    mb.push(); mb.translate(0, hy - 0.06f, 0.025f); mb.scale(0.075f, 0.06f, 0.08f);
    mb.sphere({0, 0, 0}, 1.0f, sk, 5, 10);
    mb.pop();
    // nose, ears, brow ridge
    mb.push(); mb.translate(0, hy - 0.01f, 0.1f); mb.rotateX(-0.25f);
    mb.bevelBox({0, 0, 0}, {0.03f, 0.055f, 0.04f}, 0.012f, shade(sk, 0.97f));
    mb.pop();
    for (float s : {-1.0f, 1.0f}) {
        mb.push(); mb.translate(s * 0.093f, hy - 0.005f, -0.005f); mb.scale(0.35f, 1, 0.7f);
        mb.sphere({0, 0, 0}, 0.035f, shade(sk, 0.93f), 3, 6);
        mb.pop();
    }
    // eyes (white + dark iris), brows, mouth
    mb.mat(Mat::Plain);
    for (float s : {-1.0f, 1.0f}) {
        mb.sphere({s * 0.036f, hy + 0.018f, 0.088f}, 0.014f, hex(0xeeeae4), 3, 6);
        mb.sphere({s * 0.036f, hy + 0.018f, 0.1f}, 0.0075f, hex(0x2a2018), 3, 5);
        mb.push(); mb.translate(s * 0.037f, hy + 0.043f, 0.097f); mb.rotateZ(s * -0.12f);
        mb.box({0, 0, 0}, {0.038f, 0.008f, 0.01f}, st.granny ? hex(0x9a9690) : shade(L.hair, 0.9f));
        mb.pop();
        if (st.granny) {   // glasses
            mb.push(); mb.translate(s * 0.036f, hy + 0.018f, 0.108f);
            mb.torus({0, 0, 0}, 0.022f, 0.003f, hex(0x333333), 3, 10);
            mb.pop();
        }
    }
    mb.box({0, hy - 0.055f, 0.094f}, {0.04f, 0.007f, 0.008f}, hex(0x8a4a42));
    // hair / headwear
    mb.mat(Mat::Fabric);
    if (st.granny) {
        static const unsigned scarves[4] = {0xb03a3a, 0x3a5a9a, 0xc8a030, 0x7a7a7a};
        Color scf = hex(scarves[(unsigned)(st.shirt.r + st.shirt.g) % 4]);
        mb.push(); mb.translate(0, hy + 0.005f, -0.008f); mb.scale(1.02f, 1.0f, 1.0f);
        mb.sphereCap({0, 0, 0}, 0.128f, scf, 0, kPi * 0.62f, 5, 12);
        mb.pop();
        mb.push(); mb.translate(0, hy - 0.08f, -0.07f); mb.rotateX(-0.5f);
        mb.cone({0, -0.04f, 0}, 0.05f, 0.1f, scf, 6);
        mb.pop();
        mb.sphere({0, hy - 0.12f, 0.06f}, 0.022f, scf, 3, 6);   // knot
    } else if (st.cop) {
        Color cap = hex(0x2a3a5a);
        mb.lathe({{0.0f, hy + 0.13f}, {0.13f, hy + 0.14f}, {0.135f, hy + 0.11f}, {0.11f, hy + 0.06f}, {0.105f, hy + 0.04f}}, cap, 12, 50);
        mb.push(); mb.translate(0, hy + 0.05f, 0.1f); mb.rotateX(0.25f);
        mb.bevelBox({0, 0, 0}, {0.17f, 0.012f, 0.08f}, 0.005f, hex(0x111111));
        mb.pop();
        mb.mat(Mat::Plain);
        mb.box({0, hy + 0.08f, 0.11f}, {0.18f, 0.03f, 0.01f}, hex(0xb02020));
        mb.sphere({0, hy + 0.11f, 0.13f}, 0.015f, hex(0xd8b020), 3, 6);
    } else if (st.digger) {   // hard hat + headlamp
        mb.mat(Mat::PaintedMetal);
        Color hat = hex(0xd8a020);
        mb.lathe({{0.0f, hy + 0.15f}, {0.08f, hy + 0.14f}, {0.12f, hy + 0.08f}, {0.125f, hy + 0.04f}, {0.15f, hy + 0.035f}, {0.15f, hy + 0.025f}}, hat, 12, 45);
        mb.bevelBox({0, hy + 0.08f, 0.115f}, {0.05f, 0.035f, 0.03f}, 0.01f, hex(0x2a2a2a));
        mb.mat(Mat::Emissive);
        mb.box({0, hy + 0.08f, 0.131f}, {0.035f, 0.022f, 0.003f}, hex(0xfff2b8));
    } else if (!L.bald) {
        mb.push(); mb.translate(0, hy + 0.012f, -0.012f); mb.scale(1.06f, 1.0f, 1.02f);
        mb.sphereCap({0, 0, 0}, 0.115f, L.hair, 0, L.longHair ? kPi * 0.55f : kPi * 0.42f, 4, 12);
        mb.pop();
        if (L.longHair) {
            mb.push(); mb.translate(0, hy - 0.08f, -0.05f); mb.scale(0.95f, 1.6f, 0.65f);
            mb.sphere({0, 0, 0}, 0.11f, L.hair, 5, 10);
            mb.pop();
        }
    } else {
        mb.push(); mb.translate(0, hy - 0.02f, -0.02f); mb.scale(1.04f, 0.6f, 1.0f);
        mb.sphereCap({0, 0, 0}, 0.11f, L.hair, kPi * 0.45f, kPi * 0.25f, 2, 12);
        mb.pop();
    }
    if (L.beard) {
        mb.push(); mb.translate(0, hy - 0.075f, 0.05f); mb.scale(0.075f, 0.055f, 0.06f);
        mb.sphere({0, 0, 0}, 1.0f, L.hair, 4, 8);
        mb.pop();
    }
}

void torsoMesh(MeshBuilder& mb, const Look& L, const PersonStyle& st, float y0) {
    // y0 = hip height (seated: lower). Lofted torso with clothes.
    float b = L.build, f = st.female ? 1.0f : 0.0f;
    mb.mat(Mat::Fabric);
    // pelvis (pants)
    std::vector<std::vector<Vector3>> pel = {ellipse(y0 - 0.06f, 0.15f * b, 0.1f), ellipse(y0 + 0.04f, 0.165f * b + f * 0.015f, 0.11f),
                                             ellipse(y0 + 0.12f, 0.15f * b, 0.1f)};
    mb.loft(pel, L.pants, true, 60, true, false);
    if (L.skirt) {
        float len = st.granny ? 0.62f : 0.42f;
        mb.lathe({{0.0f, y0 - len}, {0.25f, y0 - len}, {0.2f, y0 - len * 0.5f}, {0.16f, y0 + 0.05f}, {0.15f, y0 + 0.12f}}, L.pants, 12, 50);
    }
    // torso (shirt / jacket)
    Color top = L.shirt;
    float sh = kShoulderY - kHipY + y0;
    std::vector<std::vector<Vector3>> tor = {ellipse(y0 + 0.1f, 0.15f * b, 0.1f),
                                             ellipse(y0 + 0.22f, (0.145f - f * 0.02f) * b, 0.1f),
                                             ellipse(y0 + 0.38f, 0.175f * b, 0.115f + f * 0.02f, f * 0.015f),
                                             ellipse(sh - 0.04f, 0.19f * b, 0.105f),
                                             ellipse(sh + 0.03f, 0.13f * b, 0.08f),
                                             ellipse(sh + 0.07f, 0.06f, 0.055f)};
    mb.loft(tor, top, true, 55, false, true);
    // shoulder caps
    for (float s : {-1.0f, 1.0f}) mb.sphere({s * (kShoulderX - 0.015f) * b, sh - 0.02f, 0}, 0.055f * b, top, 4, 8);
    if (L.jacket) {   // open jacket front edges + collar + pockets
        Color jc = shade(top, 0.8f);
        for (float s : {-1.0f, 1.0f}) {
            mb.push(); mb.translate(s * 0.045f, (y0 + sh) / 2 + 0.02f, 0.12f);
            mb.box({0, 0, 0}, {0.012f, sh - y0 - 0.12f, 0.01f}, jc);
            mb.pop();
            mb.bevelBox({s * 0.09f, y0 + 0.2f, 0.105f}, {0.08f, 0.06f, 0.012f}, 0.005f, jc);
        }
        mb.lathe({{0.075f, sh + 0.02f}, {0.085f, sh + 0.06f}, {0.07f, sh + 0.09f}}, jc, 10, 50);
    }
    if (st.cop) {   // belt + shoulder straps + badge
        mb.mat(Mat::Plain);
        mb.lathe({{0.155f * b, y0 + 0.1f}, {0.155f * b, y0 + 0.15f}}, hex(0x1a1a1a), 10, 30);
        mb.box({0, y0 + 0.125f, 0.105f}, {0.05f, 0.04f, 0.01f}, hex(0xc8b040));
        mb.box({0.08f, sh - 0.12f, 0.11f}, {0.04f, 0.05f, 0.01f}, hex(0xd8c050));
    } else if (st.digger) {   // backpack + straps
        mb.mat(Mat::Fabric);
        mb.bevelBox({0, y0 + 0.32f, -0.17f}, {0.3f, 0.38f, 0.16f}, 0.04f, hex(0x4a4a30));
        mb.bevelBox({0, y0 + 0.2f, -0.26f}, {0.24f, 0.12f, 0.05f}, 0.02f, hex(0x3a3a24));
        for (float s : {-1.0f, 1.0f}) mb.box({s * 0.09f, y0 + 0.34f, 0.105f}, {0.035f, 0.3f, 0.01f}, hex(0x2a2a1a));
    } else if (!st.granny && !st.sitting) {
        mb.mat(Mat::Plain);
        mb.box({0.08f, sh - 0.15f, 0.115f}, {0.07f, 0.035f, 0.008f}, hex(0xffffff));   // shop/ID badge
    }
}

}  // namespace

PersonModel buildPerson(const PersonStyle& st) {
    PersonModel pm;
    Look L = makeLook(st);
    const bool sit = st.sitting;
    const float y0 = sit ? 0.5f : kHipY;          // hip height
    const float hy = (kShoulderY - kHipY) + y0 + 0.2f;   // head centre
    pm.hipL = {-kHipX, kHipY, 0};
    pm.hipR = {kHipX, kHipY, 0};
    pm.shoulderL = {-kShoulderX * L.build, kShoulderY, 0};
    pm.shoulderR = {kShoulderX * L.build, kShoulderY, 0};
    pm.knee = {0, -kThigh, 0};
    pm.elbow = {0, -kUpper, 0};
    bool bareShin = L.skirt;
    {
        MeshBuilder mb;
        torsoMesh(mb, L, st, y0);
        headMesh(mb, L, st, hy);
        if (sit) {
            // seated: thighs forward, shins down, forearms on the lap — baked into the body
            for (int side = 0; side < 2; side++) {
                float x = side ? kHipX : -kHipX;
                mb.push(); mb.translate(x, y0, 0); mb.rotateX(-kPi / 2 + 0.05f);
                thighMesh(mb, L);
                mb.translate(0, -kThigh, 0); mb.rotateX(kPi / 2 - 0.1f);
                shinMesh(mb, L, bareShin);
                mb.pop();
                float sx = (side ? 1.0f : -1.0f) * kShoulderX * L.build;
                mb.push(); mb.translate(sx, kShoulderY - kHipY + y0, 0); mb.rotateX(-0.25f); mb.rotateZ(side ? 0.08f : -0.08f);
                upperArmMesh(mb, L);
                mb.translate(0, -kUpper, 0); mb.rotateX(-1.15f);
                foreArmMesh(mb, L, st, side == 1);
                mb.pop();
            }
            pm.hasLegs = false;
        }
        pm.body = mb.build();
    }
    if (!sit) {
        for (int side = 0; side < 2; side++) {
            MeshBuilder t, s, u, f;
            thighMesh(t, L);
            shinMesh(s, L, bareShin);
            upperArmMesh(u, L);
            foreArmMesh(f, L, st, side == 1);
            (side ? pm.legR : pm.legL) = t.build();
            (side ? pm.shinR : pm.shinL) = s.build();
            (side ? pm.armR : pm.armL) = u.build();
            (side ? pm.foreR : pm.foreL) = f.build();
        }
    }
    return pm;
}

void animatePerson(const PersonModel& pm, const Matrix& base, float phase, float armWave,
                   const std::function<void(const gfx::MeshSet&, const Matrix&)>& draw, float walkAmount) {
    draw(pm.body, base);
    if (!pm.hasLegs) return;
    float amt = walkAmount >= 0 ? walkAmount : (phase != 0 ? 1.0f : 0.0f);
    auto M = [](const Matrix& local, const Matrix& parent) { return MatrixMultiply(local, parent); };
    for (int side = 0; side < 2; side++) {
        float p = phase + (side ? kPi : 0);
        float swing = sinf(p) * 0.55f * amt;                                  // + = leg back
        float knee = (0.08f + 0.7f * std::max(0.0f, -cosf(p)) * (sinf(p) > -0.3f ? 1.0f : 0.4f)) * amt + 0.04f;
        Vector3 hip = side ? pm.hipR : pm.hipL;
        Matrix thigh = M(MatrixRotateX(swing), M(MatrixTranslate(hip.x, hip.y, hip.z), base));
        Matrix shin = M(MatrixRotateX(knee), M(MatrixTranslate(pm.knee.x, pm.knee.y, pm.knee.z), thigh));
        draw(side ? pm.legR : pm.legL, thigh);
        if (!(side ? pm.shinR : pm.shinL).empty()) draw(side ? pm.shinR : pm.shinL, shin);
        // arms swing opposite to the legs; right arm can wave
        float as = -sinf(p) * 0.45f * amt;
        Vector3 sh = side ? pm.shoulderR : pm.shoulderL;
        float out = side ? 0.07f + armWave : -0.07f;
        Matrix upper = M(M(MatrixRotateX(as), MatrixRotateZ(out)), M(MatrixTranslate(sh.x, sh.y, sh.z), base));
        float elbow = -(0.18f + 0.3f * std::max(0.0f, -sinf(p)) * amt) - (side && armWave > 0.5f ? 0.6f : 0);
        Matrix fore = M(MatrixRotateX(elbow), M(MatrixTranslate(pm.elbow.x, pm.elbow.y, pm.elbow.z), upper));
        draw(side ? pm.armR : pm.armL, upper);
        if (!(side ? pm.foreR : pm.foreL).empty()) draw(side ? pm.foreR : pm.foreL, fore);
    }
}

void appendPerson(MeshBuilder& mb, const PersonStyle& st, float phase) {
    // Bakes a posed person by replaying the part builders under the animated transforms.
    Look L = makeLook(st);
    PersonStyle s2 = st;
    // build parts directly into mb (no GPU upload)
    const bool sit = st.sitting;
    const float y0 = sit ? 0.5f : kHipY, hy = (kShoulderY - kHipY) + y0 + 0.2f;
    torsoMesh(mb, L, s2, y0);
    headMesh(mb, L, s2, hy);
    for (int side = 0; side < 2; side++) {
        float p = phase + (side ? kPi : 0), amt = phase != 0 ? 1.0f : 0.0f;
        float swing = sit ? -kPi / 2 + 0.05f : sinf(p) * 0.55f * amt;
        float knee = sit ? kPi / 2 - 0.1f : (0.08f + 0.7f * std::max(0.0f, -cosf(p))) * amt + 0.04f;
        mb.push(); mb.translate(side ? kHipX : -kHipX, y0, 0); mb.rotateX(swing);
        thighMesh(mb, L);
        mb.translate(0, -kThigh, 0); mb.rotateX(knee);
        shinMesh(mb, L, L.skirt);
        mb.pop();
        float as = sit ? -0.25f : -sinf(p) * 0.45f * amt;
        mb.push(); mb.translate((side ? 1.0f : -1.0f) * kShoulderX * L.build, kShoulderY - kHipY + y0, 0);
        mb.rotateX(as); mb.rotateZ(side ? 0.07f : -0.07f);
        upperArmMesh(mb, L);
        mb.translate(0, -kUpper, 0); mb.rotateX(sit ? -1.15f : -0.2f);
        foreArmMesh(mb, L, s2, side == 1);
        mb.pop();
    }
}

}  // namespace models
