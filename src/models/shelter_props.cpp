// Bomb-shelter equipment: crates, FVU, generator, tanks, beds, desks, lockers, hermetic doors,
// ladders, lamps, pipes, cable trays, ducts, hatch.
#include "models/models.h"
#include "models/detail.h"
#include "tex/texgen.h"
#include "raymath.h"
#include <cmath>

namespace models {
using gfx::Mat;
void barrelMat(MeshBuilder& mb, Color c, gfx::MatId m);
using namespace detail;

namespace {

// planked box side: boards along X, in the plane z = const, facing ±Z
void boards(MeshBuilder& mb, float cx, float y0, float y1, float z, float w, float t, int n, Color c, Rng& r) {
    float h = (y1 - y0) / n;
    for (int i = 0; i < n; i++)
        mb.bevelBox({cx, y0 + h * (i + 0.5f), z}, {w, h - 0.006f, t}, 0.006f, shade(c, r.range(0.88f, 1.08f)));
}

void handwheel(MeshBuilder& mb, float R, Color c, int spokes = 3) {
    // wheel in the local XY plane (axis Z), hub at origin
    mb.torus({0, 0, 0}, R, R * 0.12f, c, 6, 20);
    for (int i = 0; i < spokes; i++) {
        float a = i * 2 * kPi / spokes;
        detail::rod(mb, {0, 0, 0}, {cosf(a) * R, sinf(a) * R, 0}, R * 0.12f, c);
    }
    latheZ(mb, {0, 0, -0.04f}, {{0.0f, 0.0f}, {R * 0.22f, 0.0f}, {R * 0.22f, 0.08f}, {0.0f, 0.1f}}, shade(c, 0.85f), 10, 50);
    // spinner knob
    mb.push(); mb.translate(R * 0.86f, 0, 0.02f);
    latheZ(mb, {0, 0, 0}, {{0.0f, 0.0f}, {0.02f, 0.0f}, {0.022f, 0.08f}, {0.0f, 0.09f}}, hex(0x2a2a2a), 6, 50);
    mb.pop();
}

void flangeRing(MeshBuilder& mb, Vector3 c, float r, Color col, bool alongY) {
    mb.push(); mb.translate(c.x, c.y, c.z);
    if (!alongY) mb.rotateZ(kPi / 2);
    mb.cylinder({0, 0, 0}, r * 1.35f, r * 1.35f, 0.04f, col, 12, true);
    mb.pop();
}

void gauge(MeshBuilder& mb, Vector3 p, float r) {
    mb.push(); mb.translate(p.x, p.y, p.z);
    latheZ(mb, {0, 0, 0}, {{r, 0.0f}, {r, 0.03f}, {r * 0.9f, 0.035f}}, hex(0x2a2a2a), 12, 40);
    mb.mat(xmat(XMat::Ceramic));
    mb.push(); mb.rotateX(kPi / 2);
    mb.cylinder({0, 0.032f, 0}, r * 0.88f, r * 0.88f, 0.004f, hex(0xe8e4d4), 12, true);
    mb.pop();
    mb.mat(Mat::Plain);
    detail::rod(mb, {0, 0, 0.037f}, {r * 0.5f, r * 0.45f, 0.037f}, 0.006f, hex(0xaa2020));
    mb.pop();
}

}  // namespace

// ----------------------------------------------------------------------------- crates

void crateBody(MeshBuilder& mb, unsigned seed) {
    // 1.4 x 0.4 x 0.8 open-top crate: planked sides, corner irons, rope handles, stencil label
    Rng r(seed + 5);
    gfx::MatId label = tex::crateLabelMaterial("ПРОТИВОГАЗЫ", seed);
    Color wood = hex(0x8a8a5c);
    mb.mat(Mat::CrateWood);
    mb.bevelBox({0, 0.03f, 0}, {1.36f, 0.06f, 0.76f}, 0.01f, shade(wood, 0.8f));
    boards(mb, 0, 0.04f, 0.37f, 0.38f, 1.4f, 0.04f, 3, wood, r);
    boards(mb, 0, 0.04f, 0.37f, -0.38f, 1.4f, 0.04f, 3, wood, r);
    for (float s : {-1.0f, 1.0f}) {
        mb.push(); mb.translate(s * 0.68f, 0, 0); mb.rotateY(kPi / 2);
        boards(mb, 0, 0.04f, 0.37f, 0, 0.72f, 0.04f, 3, shade(wood, 0.95f), r);
        mb.pop();
    }
    // stencil label panel (front and back)
    mb.mat(label);
    mb.boxLabel({0, 0.21f, 0.401f}, {0.9f, 0.24f, 0.002f}, WHITE);
    mb.boxLabel({0, 0.21f, -0.401f}, {0.9f, 0.24f, 0.002f}, WHITE);
    // corner irons and bands
    mb.mat(Mat::RustMetal);
    Color m = hex(0x6a6a62);
    for (float a : {-1.0f, 1.0f})
        for (float b : {-1.0f, 1.0f}) mb.bevelBox({a * 0.69f, 0.2f, b * 0.39f}, {0.05f, 0.4f, 0.05f}, 0.01f, m);
    for (float x : {-0.5f, 0.5f})
        for (float b : {-1.0f, 1.0f}) mb.boxFaces({x, 0.2f, b * 0.405f}, {0.05f, 0.38f, 0.008f}, 16 | 32 | 1 | 2, m);
    mb.bevelBox({0, 0.33f, 0.415f}, {0.1f, 0.08f, 0.02f}, 0.005f, m);   // hasp
    // rope handles on the ends
    mb.mat(Mat::Fabric);
    for (float s : {-1.0f, 1.0f}) {
        mb.push(); mb.translate(s * 0.715f, 0.24f, 0); mb.rotateY(kPi / 2);
        mb.torus({0, 0, 0}, 0.09f, 0.015f, hex(0x8a7a5a), 5, 12, kPi);
        mb.pop();
    }
    // wood-wool packing inside
    mb.mat(Mat::Plain);
    mb.box({0, 0.075f, 0}, {1.3f, 0.03f, 0.7f}, hex(0x9a8a5a));
}

void crateLid(MeshBuilder& mb, unsigned seed) {
    Rng r(seed + 9);
    Color wood = hex(0x9a9a6a);
    mb.mat(Mat::CrateWood);
    for (int i = 0; i < 4; i++) mb.bevelBox({0, 0, 0.1f + i * 0.2f}, {1.4f, 0.05f, 0.195f}, 0.008f, shade(wood, r.range(0.88f, 1.06f)));
    for (float x : {-0.55f, 0.55f}) mb.bevelBox({x, -0.035f, 0.4f}, {0.08f, 0.025f, 0.72f}, 0.006f, shade(wood, 0.85f));
    mb.mat(Mat::RustMetal);
    for (float x : {-0.45f, 0.45f}) mb.bevelBox({x, 0.03f, 0.05f}, {0.12f, 0.015f, 0.12f}, 0.004f, hex(0x5a5a52));   // hinges
    mb.bevelBox({0, 0.0f, 0.81f}, {0.1f, 0.08f, 0.02f}, 0.005f, hex(0x6a6a62));
}

void militaryCrate(MeshBuilder& mb, unsigned seed) {
    Rng r(seed);
    Color g = hex(0x4a5a34);
    mb.mat(Mat::CrateWood);
    mb.bevelBox({0, 0.2f, 0}, {0.9f, 0.4f, 0.5f}, 0.015f, g);
    for (float x : {-0.36f, 0.36f}) mb.bevelBox({x, 0.2f, 0}, {0.06f, 0.42f, 0.52f}, 0.01f, shade(g, 0.85f));
    mb.bevelBox({0, 0.41f, 0}, {0.92f, 0.03f, 0.52f}, 0.008f, shade(g, 0.9f));
    mb.mat(tex::signMaterial(r.chance(0.5f) ? "ПАТРОНЫ 7,62" : "ГП-5 · 20 ШТ", Color{74, 90, 52, 255}, Color{230, 226, 200, 255}, 256, 96, false, false));
    mb.boxLabel({0, 0.22f, 0.252f}, {0.55f, 0.2f, 0.002f}, WHITE);
    mb.mat(Mat::RustMetal);
    for (float s : {-1.0f, 1.0f}) {
        mb.push(); mb.translate(s * 0.47f, 0.28f, 0); mb.rotateY(kPi / 2);
        mb.torus({0, 0, 0}, 0.06f, 0.01f, hex(0x3a3a34), 4, 10, kPi);
        mb.pop();
    }
    for (float x : {-0.2f, 0.2f}) mb.bevelBox({x, 0.36f, 0.255f}, {0.06f, 0.06f, 0.02f}, 0.005f, hex(0x5a5a50));
}

// ----------------------------------------------------------------------------- FVU

void fvu(MeshBuilder& mb) {
    Color green = hex(0x56664d), dk = hex(0x3a4a33);
    mb.mat(Mat::PaintedMetal);
    // frame/skid
    mb.bevelBox({0, 0.05f, 0}, {2.5f, 0.1f, 1.1f}, 0.02f, hex(0x2a2e28));
    // main cabinet with recessed panel
    mb.bevelBox({0, 0.95f, 0}, {2.4f, 1.7f, 1.0f}, 0.04f, green);
    mb.mat(tex::fvuPanelMaterial());
    mb.boxLabel({0, 0.95f, 0.501f}, {2.2f, 1.5f, 0.004f}, WHITE);
    mb.mat(Mat::PaintedMetal);
    for (float x : {-1.13f, 1.13f}) mb.bevelBox({x, 0.95f, 0.51f}, {0.06f, 1.6f, 0.04f}, 0.01f, dk);
    // panel bolts
    for (float x : {-1.05f, 1.05f})
        for (float y : {0.25f, 1.65f}) mb.cylinder({x, y, 0.52f}, 0.015f, 0.015f, 0.02f, hex(0x5a5a50), 6);
    // valve wheel (interactable) at (0, 1.1, 0.62) with stem
    mb.push(); mb.translate(0, 1.1f, 0.62f);
    handwheel(mb, 0.25f, hex(0xb02a1a), 3);
    mb.pop();
    cylZ(mb, {0, 1.1f, 0.55f}, 0.035f, 0.14f, hex(0x8a8a8a), 8);
    // manual blower crank on the side
    mb.mat(Mat::PaintedMetal);
    mb.push(); mb.translate(1.25f, 0.9f, 0.1f);
    latheX(mb, {0, 0, 0}, {{0.0f, 0.0f}, {0.18f, 0.0f}, {0.18f, 0.08f}, {0.0f, 0.1f}}, dk, 14, 40);
    detail::rod(mb, {0.1f, 0, 0}, {0.12f, -0.3f, 0}, 0.03f, hex(0x6a6a6a));
    cylX(mb, {0.2f, -0.3f, 0}, 0.025f, 0.15f, hex(0x2a2a2a), 8);
    mb.pop();
    // filter-absorber column on the left rear + ducts to the ceiling
    mb.mat(Mat::PaintedMetal);
    mb.push(); mb.translate(-0.5f, 1.8f, -0.2f);
    mb.lathe({{0.0f, 0.0f}, {0.34f, 0.0f}, {0.36f, 0.04f}, {0.34f, 0.08f}, {0.34f, 2.1f}, {0.36f, 2.14f}, {0.34f, 2.18f}, {0.0f, 2.2f}}, green, 16, 40);
    for (float y : {0.5f, 1.1f, 1.7f}) flangeRing(mb, {0, y, 0}, 0.27f, dk, true);
    mb.pop();
    gauge(mb, {-0.5f, 2.6f, 0.15f}, 0.07f);
    mb.mat(xmat(XMat::Chrome));
    // inlet / outlet ducts with flanges
    mb.mat(Mat::RustMetal);
    Color pipe = hex(0x8a8a80);
    mb.pipe({{0.6f, 1.8f, -0.2f}, {0.6f, 2.6f, -0.2f}, {1.5f, 2.6f, -0.3f}, {1.5f, 4.0f, -0.3f}}, 0.1f, pipe, 12, true, 0.25f);
    flangeRing(mb, {0.6f, 1.85f, -0.2f}, 0.1f, hex(0x5a5a52), true);
    flangeRing(mb, {1.5f, 3.2f, -0.3f}, 0.1f, hex(0x5a5a52), true);
    mb.pipe({{-0.5f, 4.0f, -0.2f}, {-0.5f, 4.3f, -0.2f}}, 0.12f, pipe, 12, false);
    // hand valve on the duct
    mb.push(); mb.translate(1.5f, 3.5f, -0.18f);
    handwheel(mb, 0.12f, hex(0xb02a1a), 3);
    mb.pop();
    // label plate
    mb.mat(tex::signMaterial("ФВУ-100/50", Color{31, 58, 42, 255}, Color{232, 226, 192, 255}, 512, 192, false));
    mb.boxLabel({0, 2.0f, 0.5f}, {1.6f, 0.4f, 0.03f}, WHITE);
}

// ----------------------------------------------------------------------------- generator

void generator(MeshBuilder& mb) {
    Color green = hex(0x4a6a46), dk = hex(0x2a2e2a);
    // skid frame
    mb.mat(Mat::PaintedMetal);
    for (float z : {-0.5f, 0.5f}) mb.bevelBox({0, 0.06f, z}, {1.9f, 0.12f, 0.1f}, 0.015f, dk);
    for (float x : {-0.8f, 0.8f}) mb.bevelBox({x, 0.06f, 0}, {0.1f, 0.1f, 1.1f}, 0.015f, dk);
    // engine block (left) with cylinder head + cooling fins
    mb.bevelBox({-0.35f, 0.5f, 0}, {0.8f, 0.7f, 0.8f}, 0.05f, green);
    for (int i = 0; i < 6; i++) mb.bevelBox({-0.35f, 0.9f + i * 0.045f, 0}, {0.6f, 0.02f, 0.7f - i * 0.04f}, 0.006f, shade(green, 0.85f));
    // alternator drum (right)
    latheX(mb, {0.15f, 0.5f, 0}, {{0.0f, 0.0f}, {0.3f, 0.0f}, {0.32f, 0.05f}, {0.32f, 0.6f}, {0.3f, 0.65f}, {0.0f, 0.66f}}, green, 16, 40);
    // control panel (front +Z, keeps the generator panel texture)
    mb.bevelBox({0.45f, 0.55f, 0.42f}, {0.6f, 0.5f, 0.12f}, 0.02f, shade(green, 0.9f));
    mb.mat(tex::generatorPanelMaterial());
    mb.boxLabel({0.45f, 0.55f, 0.482f}, {0.54f, 0.44f, 0.004f}, WHITE);
    // radiator grille
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({-0.78f, 0.55f, 0}, {0.06f, 0.7f, 0.75f}, 0.01f, dk);
    for (int i = 0; i < 7; i++) mb.boxFaces({-0.815f, 0.25f + i * 0.09f, 0}, {0.01f, 0.03f, 0.66f}, 2 | 4, hex(0x5a5a52));
    // fuel tank on top
    latheX(mb, {-0.6f, 1.25f, -0.15f}, {{0.0f, 0.0f}, {0.16f, 0.0f}, {0.18f, 0.04f}, {0.18f, 0.66f}, {0.16f, 0.7f}, {0.0f, 0.7f}}, hex(0xb83a2a), 12, 40);
    mb.cylinder({-0.3f, 1.45f, -0.15f}, 0.04f, 0.04f, 0.05f, hex(0xd8b020), 8);
    // exhaust: manifold + muffler + stack
    mb.mat(Mat::RustMetal);
    mb.pipe({{-0.35f, 0.9f, -0.35f}, {-0.35f, 1.1f, -0.45f}, {0.4f, 1.1f, -0.45f}}, 0.04f, hex(0x4a3a30), 8, false, 0.08f);
    latheX(mb, {0.4f, 1.1f, -0.45f}, {{0.0f, 0.0f}, {0.1f, 0.02f}, {0.1f, 0.38f}, {0.0f, 0.4f}}, hex(0x3a3a3a), 12, 50);
    mb.pipe({{0.75f, 1.1f, -0.45f}, {0.85f, 1.1f, -0.45f}, {0.85f, 1.7f, -0.45f}}, 0.035f, hex(0x2a2a2a), 8, true, 0.06f);
    // start lever (red) on the -X side (interactable)
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({-0.86f, 0.9f, 0}, {0.06f, 0.2f, 0.2f}, 0.015f, dk);
    detail::rod(mb, {-0.9f, 0.9f, 0}, {-0.98f, 1.2f, 0.05f}, 0.035f, hex(0xaa2200));
    mb.mat(Mat::Plain);
    mb.sphere({-0.99f, 1.23f, 0.05f}, 0.045f, hex(0x1a1a1a), 5, 8);
    // cable to the wall
    mb.pipe({{0.8f, 0.4f, 0.0f}, {1.0f, 0.1f, 0.1f}, {1.4f, 0.03f, 0.2f}, {1.8f, 0.03f, 0.3f}}, 0.02f, hex(0x111111), 5, false, 0.1f);
}

// ----------------------------------------------------------------------------- tanks, beds, furniture

void waterTank(MeshBuilder& mb) {
    Color c = hex(0x6a8a9a);
    mb.mat(Mat::PaintedMetal);
    mb.lathe({{0.0f, 0.12f}, {0.86f, 0.12f}, {0.9f, 0.18f}, {0.9f, 2.5f}, {0.82f, 2.62f}, {0.4f, 2.68f}, {0.0f, 2.7f}}, c, 18, 40);
    mb.mat(Mat::RustMetal);
    for (float y : {0.6f, 1.4f, 2.2f}) {
        mb.push(); mb.translate(0, y, 0);
        mb.lathe({{0.9f, -0.04f}, {0.94f, -0.03f}, {0.94f, 0.03f}, {0.9f, 0.04f}}, hex(0x4a5a62), 18, 40);
        mb.pop();
    }
    // legs
    for (int i = 0; i < 4; i++) {
        float a = i * kPi / 2 + 0.785f;
        mb.bevelBox({cosf(a) * 0.65f, 0.08f, sinf(a) * 0.65f}, {0.12f, 0.16f, 0.12f}, 0.02f, hex(0x3a3a34));
    }
    // inlet pipe to ceiling, manhole, level gauge, tap
    mb.pipe({{0.3f, 2.66f, 0}, {0.3f, 3.0f, 0}, {0.3f, 3.1f, -0.6f}, {0.3f, 4.0f, -0.6f}}, 0.06f, hex(0x8a8a80), 8, false, 0.15f);
    mb.push(); mb.translate(-0.3f, 2.66f, 0.1f);
    mb.cylinder({0, 0.04f, 0}, 0.22f, 0.22f, 0.08f, hex(0x4a5a62), 12);
    mb.pop();
    mb.pipe({{0.75f, 0.4f, 0.55f}, {0.95f, 0.4f, 0.62f}, {0.95f, 2.3f, 0.62f}, {0.75f, 2.3f, 0.55f}}, 0.02f, hex(0xa0a0a0), 6, false, 0.05f);
    mb.mat(Mat::Glass);
    mb.cylinder({0.95f, 1.35f, 0.62f}, 0.024f, 0.024f, 1.7f, hex(0x8ab0c0, 120), 6, false);
    mb.mat(Mat::RustMetal);
    mb.pipe({{0, 0.55f, 0.88f}, {0, 0.55f, 1.05f}, {0, 0.45f, 1.1f}}, 0.035f, hex(0x8a8a80), 8, true, 0.05f);   // tap
    mb.push(); mb.translate(0, 0.62f, 1.0f); mb.rotateX(kPi / 2);
    handwheel(mb, 0.06f, hex(0xb02a1a), 3);
    mb.pop();
    mb.mat(tex::signMaterial("ВОДА ПИТЬЕВАЯ", Color{230, 230, 220, 255}, Color{30, 60, 140, 255}, 256, 64, false));
    mb.push(); mb.translate(0, 1.8f, 0.91f);
    mb.boxLabel({0, 0, 0}, {0.6f, 0.15f, 0.005f}, WHITE);
    mb.pop();
}

void bunkBed(MeshBuilder& mb, Color linen) {
    Color metal = hex(0x4a4e4a);
    mb.mat(Mat::PaintedMetal);
    // tubular frame: 4 posts, head/foot rails, side rails
    for (float a : {-0.42f, 0.42f})
        for (float b : {-0.9f, 0.9f}) mb.pipe({{a, 0, b}, {a, 1.9f, b}}, 0.025f, metal, 6, true);
    for (float b : {-0.9f, 0.9f})
        for (float y : {0.42f, 0.7f, 1.22f, 1.5f, 1.85f}) mb.pipe({{-0.42f, y, b}, {0.42f, y, b}}, 0.018f, metal, 5, false);
    for (float a : {-0.42f, 0.42f})
        for (float y : {0.42f, 1.22f}) mb.pipe({{a, y, -0.9f}, {a, y, 0.9f}}, 0.02f, metal, 5, false);
    // spring mesh (dark) + mattresses + pillows + folded blanket
    for (float y : {0.43f, 1.23f}) {
        mb.mat(Mat::Plain);
        mb.box({0, y, 0}, {0.82f, 0.01f, 1.78f}, hex(0x2a2a2a));
        mb.mat(Mat::Fabric);
        Color c = y > 1 ? shade(linen, 0.85f) : linen;
        mb.bevelBox({0, y + 0.07f, 0}, {0.8f, 0.12f, 1.76f}, 0.05f, c);
        mb.bevelBox({0, y + 0.17f, -0.68f}, {0.55f, 0.1f, 0.3f}, 0.045f, hex(0xd8d4c8));
        mb.bevelBox({0, y + 0.15f, 0.55f}, {0.78f, 0.06f, 0.5f}, 0.025f, shade(c, 0.7f));
    }
    // ladder on the foot end
    mb.mat(Mat::PaintedMetal);
    for (float y : {0.75f, 1.0f}) mb.pipe({{-0.3f, y, 0.92f}, {0.3f, y, 0.92f}}, 0.015f, metal, 5, false);
}

void schoolDesk(MeshBuilder& mb) {
    Color wood = hex(0xb08a5a), iron = hex(0x3a3c3a);
    mb.mat(Mat::Wood);
    mb.push(); mb.translate(0, 0.74f, 0); mb.rotateX(0.08f);
    mb.bevelBox({0, 0, 0}, {1.1f, 0.04f, 0.5f}, 0.012f, wood);
    mb.pop();
    mb.bevelBox({0, 0.6f, -0.05f}, {1.0f, 0.02f, 0.38f}, 0.008f, shade(wood, 0.85f));   // shelf
    mb.mat(Mat::PaintedMetal);
    for (float x : {-0.5f, 0.5f}) {
        detail::rod(mb, {x, 0, -0.2f}, {x, 0.72f, -0.2f}, 0.04f, iron);
        detail::rod(mb, {x, 0, 0.2f}, {x, 0.72f, 0.2f}, 0.04f, iron);
        detail::rod(mb, {x, 0.02f, -0.25f}, {x, 0.02f, 0.95f}, 0.04f, iron);
        detail::rod(mb, {x, 0, 0.75f}, {x, 0.44f, 0.75f}, 0.035f, iron);
        detail::rod(mb, {x, 0.44f, 0.6f}, {x, 0.9f, 0.85f}, 0.03f, iron);
    }
    mb.mat(Mat::Wood);
    mb.bevelBox({0, 0.455f, 0.62f}, {1.0f, 0.035f, 0.3f}, 0.01f, shade(wood, 0.8f));
    mb.push(); mb.translate(0, 0.72f, 0.82f); mb.rotateX(-0.2f);
    mb.bevelBox({0, 0, 0}, {1.0f, 0.18f, 0.03f}, 0.01f, shade(wood, 0.8f));
    mb.pop();
}

void locker(MeshBuilder& mb) {
    Color c = hex(0x6a7a6a);
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 0.97f, 0}, {0.5f, 1.86f, 0.5f}, 0.015f, c);
    mb.bevelBox({0, 0.03f, 0}, {0.46f, 0.06f, 0.46f}, 0.01f, hex(0x2a2a2a));
    // door panel slightly proud, vent slots, handle, name card
    mb.bevelBox({0, 0.97f, 0.255f}, {0.44f, 1.76f, 0.02f}, 0.008f, shade(c, 1.06f));
    mb.mat(Mat::Plain);
    for (int i = 0; i < 5; i++) {
        mb.box({0, 1.62f - i * 0.045f, 0.267f}, {0.28f, 0.015f, 0.004f}, hex(0x1a1a1a));
        mb.box({0, 0.4f - i * 0.045f, 0.267f}, {0.28f, 0.015f, 0.004f}, hex(0x1a1a1a));
    }
    mb.box({0, 1.3f, 0.267f}, {0.12f, 0.06f, 0.004f}, hex(0xe8e4d8));
    mb.mat(xmat(XMat::Chrome));
    mb.bevelBox({0.16f, 1.0f, 0.275f}, {0.03f, 0.14f, 0.025f}, 0.008f, hex(0xb0b0b0));
}

void canShelf(MeshBuilder& mb, unsigned seed) {
    Rng r(seed);
    Color wood = hex(0x8a6a48);
    mb.mat(Mat::Wood);
    for (float x : {-1.08f, 1.08f}) mb.bevelBox({x, 0.8f, 0}, {0.04f, 1.6f, 0.4f}, 0.008f, shade(wood, 0.9f));
    mb.boxFaces({0, 0.8f, -0.19f}, {2.2f, 1.6f, 0.02f}, 16, shade(wood, 0.7f));
    for (float y : {0.05f, 0.45f, 0.85f, 1.25f, 1.58f}) mb.bevelBox({0, y, 0}, {2.14f, 0.03f, 0.38f}, 0.006f, wood);
    static const unsigned cc[5] = {0xaa3322, 0x3a6a3a, 0xaaa030, 0x5a6a8a, 0xb0b4b8};
    for (float y : {0.07f, 0.47f, 0.87f, 1.27f}) {
        float x = -1.0f;
        while (x < 0.95f) {
            if (r.chance(0.25f)) { x += 0.18f; continue; }   // gaps where cans were taken
            int kind = r.i(0, 2);
            if (kind == 2) {   // glass jar (preserves)
                mb.mat(Mat::Glass);
                mb.cylinder({x, y + 0.1f, 0.05f}, 0.055f, 0.055f, 0.2f, hex(0xa86a30, 200), 8);
                mb.mat(Mat::PaintedMetal);
                mb.cylinder({x, y + 0.21f, 0.05f}, 0.05f, 0.05f, 0.02f, hex(0xc8c8c0), 8);
                x += 0.13f;
            } else {   // tin can stack
                mb.mat(Mat::PaintedMetal);
                Color c = hex(cc[r.i(0, 4)]);
                int st = r.i(1, 2);
                for (int k = 0; k < st; k++) {
                    mb.cylinder({x, y + 0.055f + k * 0.112f, 0.05f}, 0.05f, 0.05f, 0.11f, hex(0xb8bcc0), 8, k == st - 1);
                    mb.cylinder({x, y + 0.055f + k * 0.112f, 0.05f}, 0.0515f, 0.0515f, 0.07f, c, 8, false);
                }
                x += 0.115f;
            }
        }
    }
}

void toiletStall(MeshBuilder& mb) {
    // Soviet floor-mounted toilet: ceramic bowl + seat + cistern on a pipe
    mb.mat(xmat(XMat::Ceramic));
    Color w = hex(0xe8e8e0);
    mb.push(); mb.translate(0, 0, 0.05f); mb.scale(1, 1, 1.3f);
    mb.lathe({{0.0f, 0.0f}, {0.13f, 0.0f}, {0.12f, 0.15f}, {0.17f, 0.36f}, {0.19f, 0.4f}, {0.16f, 0.41f}, {0.1f, 0.3f}, {0.0f, 0.28f}}, w, 14, 40);
    mb.pop();
    mb.mat(Mat::Plain);
    mb.push(); mb.translate(0, 0.42f, 0.05f); mb.scale(1, 1, 1.3f); mb.rotateX(kPi / 2);
    mb.torus({0, 0, 0}, 0.15f, 0.025f, hex(0x2a2a2a), 5, 16);
    mb.pop();
    mb.mat(xmat(XMat::Ceramic));
    mb.bevelBox({0, 1.5f, -0.22f}, {0.42f, 0.22f, 0.16f}, 0.03f, w);
    mb.mat(Mat::RustMetal);
    mb.pipe({{0, 1.4f, -0.2f}, {0, 0.4f, -0.2f}, {0, 0.32f, -0.1f}}, 0.022f, hex(0x7a7a72), 6, false, 0.06f);
    detail::rod(mb, {0.18f, 1.5f, -0.2f}, {0.2f, 1.1f, -0.15f}, 0.008f, hex(0x5a5a52));   // flush chain
}

void radioStation(MeshBuilder& mb) {
    Color c = hex(0x4a4a44), dk = hex(0x2a2a2a);
    mb.mat(Mat::PaintedMetal);
    // desk
    mb.bevelBox({0, 0.76f, 0}, {2.2f, 0.06f, 0.8f}, 0.015f, c);
    for (float x : {-1.0f, 1.0f}) mb.bevelBox({x, 0.37f, 0}, {0.12f, 0.74f, 0.74f}, 0.01f, shade(c, 0.9f));
    // transceiver rack
    mb.bevelBox({0, 1.1f, -0.1f}, {1.1f, 0.6f, 0.5f}, 0.03f, hex(0x3a4038));
    mb.mat(tex::signMaterial("Р-250", Color{26, 42, 26, 255}, Color{102, 255, 102, 255}, 128, 64, true));
    mb.boxLabel({-0.25f, 1.25f, 0.151f}, {0.4f, 0.14f, 0.004f}, WHITE);
    mb.mat(Mat::PaintedMetal);
    for (int i = 0; i < 5; i++) {
        mb.push(); mb.translate(-0.4f + i * 0.2f, 0.95f, 0.16f);
        latheZ(mb, {0, 0, 0}, {{0.035f, 0.0f}, {0.035f, 0.03f}, {0.02f, 0.045f}, {0.0f, 0.045f}}, dk, 10, 40);
        mb.pop();
    }
    gauge(mb, {0.3f, 1.25f, 0.15f}, 0.07f);
    // headset + microphone + morse key
    mb.mat(Mat::Plain);
    mb.push(); mb.translate(0.7f, 0.86f, 0.15f);
    mb.torus({0, 0, 0}, 0.09f, 0.012f, dk, 4, 12, kPi);
    for (float s : {-1.0f, 1.0f}) { mb.push(); mb.translate(s * 0.09f, 0, 0); mb.rotateZ(kPi / 2); mb.cylinder({0, 0, 0}, 0.04f, 0.04f, 0.03f, dk, 10); mb.pop(); }
    mb.pop();
    mb.bevelBox({-0.7f, 0.81f, 0.2f}, {0.12f, 0.03f, 0.16f}, 0.01f, dk);
    detail::rod(mb, {-0.7f, 0.83f, 0.2f}, {-0.7f, 0.86f, 0.3f}, 0.012f, hex(0x9a9a9a));
    // antenna cable up the wall
    mb.pipe({{0.4f, 1.4f, -0.3f}, {0.4f, 2.5f, -0.38f}, {0.4f, 3.9f, -0.38f}}, 0.012f, hex(0x111111), 5, false, 0.1f);
}

void workbenchShelter(MeshBuilder& mb) {
    Color wood = hex(0x8a7a5a);
    mb.mat(Mat::Wood);
    mb.bevelBox({0, 0.87f, 0}, {2.6f, 0.06f, 0.8f}, 0.012f, wood);
    mb.bevelBox({0, 0.25f, 0}, {2.4f, 0.03f, 0.7f}, 0.01f, shade(wood, 0.8f));
    mb.mat(Mat::PaintedMetal);
    for (float x : {-1.2f, 1.2f})
        for (float z : {-0.33f, 0.33f}) mb.bevelBox({x, 0.42f, z}, {0.06f, 0.84f, 0.06f}, 0.01f, hex(0x3a4a3a));
    // vice
    mb.mat(Mat::RustMetal);
    Color v = hex(0x4a5a6a);
    mb.bevelBox({0.85f, 0.98f, 0.3f}, {0.18f, 0.14f, 0.2f}, 0.02f, v);
    mb.bevelBox({0.85f, 1.02f, 0.45f}, {0.18f, 0.1f, 0.05f}, 0.012f, v);
    cylZ(mb, {0.85f, 0.98f, 0.55f}, 0.012f, 0.25f, hex(0x9a9a9a), 6);
    cylX(mb, {0.85f, 0.98f, 0.66f}, 0.01f, 0.2f, hex(0x9a9a9a), 6);
    // pegboard with tools
    mb.mat(Mat::Wood);
    mb.bevelBox({0, 1.4f, -0.4f}, {2.2f, 1.0f, 0.03f}, 0.008f, hex(0x9a8a6a));
    mb.mat(Mat::PaintedMetal);
    for (int i = 0; i < 4; i++) {
        float x = -0.8f + i * 0.35f;
        detail::rod(mb, {x, 1.65f, -0.37f}, {x + 0.04f, 1.25f, -0.37f}, 0.025f, hex(0xb8bcc0));
    }
    mb.push(); mb.translate(0.6f, 1.45f, -0.36f); mb.rotateX(-kPi / 2); mb.rotateY(kPi / 2);
    item(mb, "Молоток");
    mb.pop();
    // drawer + oil can
    mb.mat(Mat::Wood);
    mb.bevelBox({-0.6f, 0.74f, 0.38f}, {0.6f, 0.18f, 0.04f}, 0.01f, shade(wood, 0.9f));
    mb.mat(Mat::PaintedMetal);
    mb.lathe({{0.0f, 0.9f}, {0.06f, 0.9f}, {0.06f, 1.0f}, {0.02f, 1.04f}, {0.0f, 1.04f}}, hex(0xb83a2a), 8, 40);
}

// ----------------------------------------------------------------------------- doors, ladders

void hermeticDoor(MeshBuilder& mb) {
    // in the local YZ plane facing +X: steel frame, thick leaf with rim, central handwheel,
    // four wedge clamps with levers, hinges on -Z, stencilled number
    Color green = hex(0x5a6a5a), dk = hex(0x3a463a);
    mb.mat(Mat::PaintedMetal);
    // frame (portal) around the leaf
    mb.bevelBox({0, 2.75f, 0}, {0.35f, 0.14f, 2.8f}, 0.03f, dk);
    for (float s : {-1.0f, 1.0f}) mb.bevelBox({0, 1.37f, s * 1.33f}, {0.35f, 2.74f, 0.14f}, 0.03f, dk);
    mb.bevelBox({0, 0.06f, 0}, {0.35f, 0.12f, 2.8f}, 0.03f, dk);
    // leaf with raised rim and stiffening ribs
    mb.bevelBox({0.02f, 1.4f, 0}, {0.22f, 2.5f, 2.4f}, 0.04f, green);
    mb.bevelBox({0.14f, 1.4f, 0}, {0.04f, 2.3f, 2.2f}, 0.015f, shade(green, 1.05f));
    for (float y : {0.6f, 2.2f}) mb.bevelBox({0.17f, y, 0}, {0.03f, 0.08f, 2.1f}, 0.01f, shade(green, 0.9f));
    // central handwheel
    mb.push(); mb.translate(0.24f, 1.3f, 0); mb.rotateY(kPi / 2);
    handwheel(mb, 0.27f, hex(0x7a7a70), 4);
    mb.pop();
    // wedge clamps (lever + pivot block) at four positions
    for (auto [y, z] : {std::pair{2.35f, -0.95f}, {2.35f, 0.95f}, {0.45f, -0.95f}, {0.45f, 0.95f}}) {
        mb.bevelBox({0.2f, y, z}, {0.08f, 0.14f, 0.1f}, 0.015f, dk);
        mb.push(); mb.translate(0.25f, y, z); mb.rotateX(z > 0 ? 0.6f : -0.6f);
        mb.bevelBox({0, 0.0f, 0}, {0.04f, 0.05f, 0.34f}, 0.012f, hex(0x8a8a80));
        mb.mat(Mat::Plain);
        mb.sphere({0.0f, 0, z > 0 ? 0.17f : -0.17f}, 0.035f, hex(0xa02a1a), 4, 8);
        mb.mat(Mat::PaintedMetal);
        mb.pop();
    }
    // hinges on -Z side
    for (float y : {0.5f, 2.3f}) {
        mb.push(); mb.translate(0.1f, y, -1.25f);
        mb.cylinder({0, 0, 0}, 0.06f, 0.06f, 0.3f, dk, 10);
        mb.pop();
    }
    // stencil
    mb.mat(tex::signMaterial("ГД-2", Color{90, 106, 90, 255}, Color{230, 230, 210, 255}, 128, 64, false, false));
    mb.push(); mb.translate(0.165f, 2.0f, 0.6f); mb.rotateY(kPi / 2);
    mb.boxLabel({0, 0, 0}, {0.45f, 0.22f, 0.004f}, WHITE);
    mb.pop();
}

void ladder(MeshBuilder& mb, float height) {
    Color c = hex(0x77775f);
    mb.mat(Mat::RustMetal);
    for (float x : {-0.4f, 0.4f}) {
        mb.bevelBox({x, height / 2, 0}, {0.06f, height, 0.05f}, 0.01f, c);
        // wall brackets
        for (float y = 0.8f; y < height; y += 2.0f) mb.bevelBox({x, y, -0.12f}, {0.04f, 0.04f, 0.22f}, 0.008f, shade(c, 0.85f));
    }
    for (float y = 0.3f; y < height; y += 0.3f) cylX(mb, {0, y, 0}, 0.016f, 0.8f, shade(c, 1.05f), 6, false);
    // safety cage hoops in the upper part
    for (float y = height - 0.3f; y > 2.4f; y -= 0.9f) {
        mb.push(); mb.translate(0, y, 0.25f); mb.rotateX(kPi / 2);
        mb.torus({0, 0, 0}, 0.42f, 0.015f, c, 4, 14, kPi);
        mb.pop();
    }
}

void barrel(MeshBuilder& mb, Color c) { barrelMat(mb, c, (gfx::MatId)Mat::RustMetal); }

void barrelMat(MeshBuilder& mb, Color c, gfx::MatId m) {
    // 200 l steel drum: two rolling hoops, chime rims, bung
    mb.mat(m);
    mb.lathe({{0.0f, 0.02f}, {0.3f, 0.02f}, {0.33f, 0.0f}, {0.35f, 0.03f}, {0.34f, 0.06f}, {0.34f, 0.28f}, {0.36f, 0.3f}, {0.34f, 0.32f},
              {0.34f, 0.58f}, {0.36f, 0.6f}, {0.34f, 0.62f}, {0.34f, 0.84f}, {0.35f, 0.87f}, {0.33f, 0.9f}, {0.3f, 0.88f}, {0.0f, 0.88f}},
             c, 14, 40);
    mb.cylinder({0.18f, 0.895f, 0.05f}, 0.035f, 0.035f, 0.02f, shade(c, 0.7f), 8);
}

void medBed(MeshBuilder& mb) {
    Color metal = hex(0xd8d8d4);
    mb.mat(Mat::PaintedMetal);
    for (float a : {-0.42f, 0.42f})
        for (float b : {-0.9f, 0.9f}) mb.pipe({{a, 0, b}, {a, b < 0 ? 0.95f : 0.7f, b}}, 0.022f, metal, 6, true);
    mb.pipe({{-0.42f, 0.95f, -0.9f}, {0.42f, 0.95f, -0.9f}}, 0.02f, metal, 6, false);
    mb.pipe({{-0.42f, 0.7f, 0.9f}, {0.42f, 0.7f, 0.9f}}, 0.02f, metal, 6, false);
    for (float a : {-0.42f, 0.42f}) mb.pipe({{a, 0.42f, -0.9f}, {a, 0.42f, 0.9f}}, 0.02f, metal, 5, false);
    mb.mat(Mat::Fabric);
    mb.bevelBox({0, 0.5f, 0}, {0.86f, 0.14f, 1.84f}, 0.05f, hex(0xdedede));
    mb.bevelBox({0, 0.62f, -0.72f}, {0.5f, 0.1f, 0.3f}, 0.045f, hex(0xf4f4f4));
    mb.bevelBox({0, 0.6f, 0.35f}, {0.88f, 0.05f, 0.9f}, 0.02f, hex(0x7a8aa0));
}

void bar(MeshBuilder& mb) {
    // one rusty hatch-grille bar (0.2 x 1.6 x 0.2 bounds): round rod with welded plates at the ends
    mb.mat(Mat::RustMetal);
    Color c = hex(0x8b4a2e);
    mb.cylinder({0, 0, 0}, 0.045f, 0.045f, 1.5f, c, 8);
    for (float y : {-0.75f, 0.75f}) mb.bevelBox({0, y, 0}, {0.18f, 0.06f, 0.12f}, 0.012f, shade(c, 0.8f));
    mb.bevelBox({0, 0, 0}, {0.14f, 0.05f, 0.1f}, 0.01f, shade(c, 0.85f));
}

void noteOnBox(MeshBuilder& mb) {
    Rng r(3);
    mb.mat(Mat::CrateWood);
    boards(mb, 0, 0.0f, 0.5f, 0.21f, 0.56f, 0.04f, 3, hex(0x6a5a4c), r);
    boards(mb, 0, 0.0f, 0.5f, -0.21f, 0.56f, 0.04f, 3, hex(0x6a5a4c), r);
    mb.bevelBox({0, 0.48f, 0}, {0.58f, 0.04f, 0.46f}, 0.008f, hex(0x7a6a5a));
    for (float x : {-0.26f, 0.26f}) mb.bevelBox({x, 0.25f, 0}, {0.04f, 0.46f, 0.4f}, 0.008f, hex(0x5a4a3c));
    // the note glows faintly so it can be found in the dark; a pencil next to it
    mb.mat(Mat::Emissive);
    mb.push(); mb.translate(0, 0.505f, 0); mb.rotateY(0.45f);
    mb.box({0, 0, 0}, {0.3f, 0.006f, 0.22f}, hex(0xffe9b0));
    mb.box({0.02f, 0.006f, 0.03f}, {0.28f, 0.004f, 0.2f}, hex(0xf0dca0));
    mb.pop();
    mb.mat(Mat::Wood);
    mb.push(); mb.translate(0.12f, 0.51f, 0.14f); mb.rotateY(1.2f); mb.rotateZ(kPi / 2);
    mb.cylinder({0, 0, 0}, 0.007f, 0.007f, 0.16f, hex(0xc84a2a), 6);
    mb.pop();
}

// ----------------------------------------------------------------------------- dressing

void cageLamp(MeshBuilder& mb, bool lit) {
    Color body = hex(0x3a3e3a);
    mb.mat(Mat::PaintedMetal);
    mb.cylinder({0, -0.03f, 0}, 0.11f, 0.11f, 0.06f, body, 8);
    mb.mat(lit ? xmat(XMat::Lamp) : xmat(XMat::Ceramic));
    mb.sphereCap({0, -0.06f, 0}, 0.085f, lit ? hex(0xffe0a0) : hex(0xd8d4c8), kPi / 2, kPi / 2, 2, 8);
    mb.mat(Mat::PaintedMetal);
    for (int i = 0; i < 2; i++) {
        mb.push(); mb.translate(0, -0.06f, 0); mb.rotateY(i * kPi / 2);
        mb.torus({0, 0, 0}, 0.1f, 0.006f, body, 3, 6, kPi);
        mb.pop();
    }
    mb.push(); mb.translate(0, -0.08f, 0); mb.rotateX(kPi / 2);
    mb.torus({0, 0, 0}, 0.095f, 0.006f, body, 3, 8);
    mb.pop();
}

void pipeRun(MeshBuilder& mb, float len, int count, Color c) {
    mb.mat(Mat::RustMetal);
    for (int i = 0; i < count; i++) {
        float y = -i * 0.16f, z = 0.12f, r = i == 0 ? 0.06f : 0.04f;
        cylX(mb, {0, y, z}, r, len, shade(c, 1.0f - 0.08f * i), 8, false);
        for (float x = -len / 2 + 0.5f; x < len / 2; x += 4.0f) {
            mb.push(); mb.translate(x, y, z); mb.rotateZ(kPi / 2);
            mb.cylinder({0, 0, 0}, r * 1.35f, r * 1.35f, 0.04f, shade(c, 0.8f), 8, true);
            mb.pop();
        }
    }
    mb.mat(Mat::PaintedMetal);
    for (float x = -len / 2 + 0.3f; x < len / 2; x += 2.5f) {
        mb.boxFaces({x, -(count - 1) * 0.08f, 0.03f}, {0.05f, count * 0.16f + 0.08f, 0.06f}, 1 | 2 | 4 | 8 | 16, hex(0x3a3a34));
        for (int i = 0; i < count; i++) mb.boxFaces({x, -i * 0.16f, 0.12f}, {0.03f, 0.03f, 0.18f}, 1 | 2 | 4 | 8 | 16, hex(0x3a3a34));
    }
}

void cableTray(MeshBuilder& mb, float len) {
    Color m = hex(0x8a8a84);
    mb.mat(Mat::PaintedMetal);
    mb.boxFaces({0, -0.3f, 0}, {len, 0.01f, 0.3f}, 4 | 8, m);
    for (float s : {-1.0f, 1.0f}) mb.boxFaces({0, -0.26f, s * 0.15f}, {len, 0.08f, 0.01f}, 4 | 16 | 32, m);
    for (float x = -len / 2 + 0.4f; x < len / 2; x += 2.5f) {
        detail::rod(mb, {x, 0, -0.15f}, {x, -0.31f, -0.15f}, 0.02f, hex(0x4a4a44));
        detail::rod(mb, {x, 0, 0.15f}, {x, -0.31f, 0.15f}, 0.02f, hex(0x4a4a44));
    }
    mb.mat(xmat(XMat::Rubber));
    const unsigned cc[4] = {0x111111, 0x1a1a1a, 0x2a2010, 0x101820};
    for (int i = 0; i < 4; i++) {
        float z = -0.1f + i * 0.065f, r = 0.018f + (i % 2) * 0.008f;
        std::vector<Vector3> pts;
        for (int k = 0; k <= 8; k++) pts.push_back({-len / 2 + len * k / 8, -0.28f + r + 0.01f * sinf(k * 1.7f + i), z});
        mb.pipe(pts, r, hex(cc[i]), 5, false);
    }
}

void ventDuct(MeshBuilder& mb, float len) {
    Color c = hex(0x8a9088);
    mb.mat(Mat::PaintedMetal);
    mb.boxFaces({0, 0, 0}, {len, 0.4f, 0.5f}, 4 | 8 | 16 | 32, c);
    for (float x = -len / 2; x <= len / 2 + 0.01f; x += 1.2f) mb.bevelBox({x, 0, 0}, {0.05f, 0.46f, 0.56f}, 0.01f, shade(c, 0.8f));
    // grille on the front
    mb.mat(Mat::Plain);
    mb.box({0, 0, 0.252f}, {0.4f, 0.25f, 0.005f}, hex(0x1a1a1a));
    mb.mat(Mat::PaintedMetal);
    for (int i = 0; i < 5; i++) mb.boxFaces({0, -0.1f + i * 0.05f, 0.258f}, {0.42f, 0.015f, 0.01f}, 16 | 4, shade(c, 0.9f));
}

void gasMaskOnHook(MeshBuilder& mb, unsigned seed) {
    mb.mat(Mat::RustMetal);
    mb.pipe({{0, 0, 0}, {0, 0, 0.08f}, {0, 0.04f, 0.1f}}, 0.008f, hex(0x5a5a52), 4, true, 0.02f);
    mb.push(); mb.translate(0, -0.2f, 0.12f); mb.scale(0.75f);
    gasMask(mb, seed % 2 ? "ГП-5" : "ГП-7");
    mb.pop();
}

void hatch(MeshBuilder& mb, bool open) {
    Color c = hex(0x4a5a46), dk = hex(0x2e362c);
    mb.mat(Mat::Concrete);
    mb.lathe({{0.55f, 0.0f}, {0.75f, 0.0f}, {0.75f, 0.12f}, {0.56f, 0.15f}, {0.55f, 0.0f}}, hex(0x8a867c), 18, 40);
    mb.mat(Mat::PaintedMetal);
    mb.push();
    if (open) { mb.translate(0, 0.15f, -0.55f); mb.rotateX(-1.9f); mb.translate(0, 0, 0.55f); }
    else mb.translate(0, 0.15f, 0);
    mb.lathe({{0.0f, 0.0f}, {0.55f, 0.0f}, {0.56f, 0.04f}, {0.5f, 0.08f}, {0.2f, 0.1f}, {0.0f, 0.1f}}, c, 18, 40);
    mb.push(); mb.translate(0, 0.16f, 0); mb.rotateX(kPi / 2);
    handwheel(mb, 0.18f, hex(0x9a2a1a), 3);
    mb.pop();
    mb.pop();
    mb.bevelBox({0, 0.14f, -0.58f}, {0.3f, 0.08f, 0.08f}, 0.02f, dk);   // hinge block
    if (open) {   // dark shaft
        mb.mat(Mat::Plain);
        mb.cylinder({0, 0.0f, 0}, 0.54f, 0.54f, 0.02f, hex(0x050505), 18);
    }
}

}  // namespace models
