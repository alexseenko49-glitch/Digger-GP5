// Cars and buses: generic Soviet-era shapes (boxy sedan, large sedan, hatchback, "loaf" van).
// Bodies are side profiles (with wheel-arch cut-outs) extruded across the width with chamfered
// edges; the greenhouse tapers inwards (tumblehome). Front = +X.
#include "models/models.h"
#include "models/detail.h"
#include "tex/texgen.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace models {
using gfx::Mat;
using namespace detail;

void wheelQ(MeshBuilder& mb, int q, float outer);

namespace {

struct CarSpec {
    float L, wb, hw, wr, sill;           // length, wheelbase, half width, wheel radius, sill height
    float noseY, cowlX, belt, deckX, tailY;
    std::vector<Vector2> house;          // greenhouse polygon (CCW, XY)
    float taper;                         // greenhouse inward slope (z per metre of height)
    float bevel;
    bool roundLights, chrome, hatch, van;
    float wheelZ;                        // wheel centre |z|
};

CarSpec spec(int style) {
    CarSpec s;
    switch (style) {
        default:
        case 0:   // boxy sedan
            s = {4.15f, 2.8f, 0.83f, 0.3f, 0.24f, 0.78f, 0.78f, 0.9f, -1.3f, 0.86f, {}, 0.16f, 0.05f, false, true, false, false, 0.74f};
            s.house = {{-1.36f, 0.9f}, {0.8f, 0.9f}, {0.18f, 1.38f}, {-0.95f, 1.39f}};
            break;
        case 1:   // large sedan (longer hood, rounder)
            s = {4.4f, 2.8f, 0.88f, 0.31f, 0.25f, 0.8f, 0.95f, 0.93f, -1.4f, 0.9f, {}, 0.2f, 0.09f, true, true, false, false, 0.76f};
            s.house = {{-1.5f, 0.93f}, {0.97f, 0.93f}, {0.3f, 1.43f}, {-0.95f, 1.44f}};
            break;
        case 2:   // hatchback (wedge nose, sloped tailgate)
            s = {4.0f, 2.8f, 0.82f, 0.29f, 0.24f, 0.7f, 0.85f, 0.88f, -1.95f, 0.88f, {}, 0.18f, 0.06f, false, false, true, false, 0.74f};
            s.house = {{-1.95f, 0.88f}, {0.87f, 0.88f}, {0.2f, 1.37f}, {-1.2f, 1.37f}, {-1.92f, 1.0f}};
            break;
        case 3:   // "loaf" van
            s = {4.4f, 2.8f, 0.97f, 0.32f, 0.36f, 1.05f, 1.75f, 1.12f, -2.12f, 1.1f, {}, 0.05f, 0.16f, true, false, false, true, 0.8f};
            s.house = {{-2.17f, 1.12f}, {1.92f, 1.12f}, {1.68f, 2.0f}, {1.45f, 2.12f}, {-1.95f, 2.13f}, {-2.17f, 1.95f}};
            break;
    }
    return s;
}

// Lower body side profile with wheel-arch cut-outs (CCW).
std::vector<Vector2> lowerProfile(const CarSpec& s) {
    std::vector<Vector2> p;
    float hl = s.L / 2;
    float ra = s.wr + 0.06f, wy = s.wr;
    p.push_back({-hl + 0.12f, s.sill});
    for (float wx : {-s.wb / 2, s.wb / 2}) {
        float t0 = asinf(std::clamp((s.sill - wy) / ra, -1.0f, 1.0f));
        const int N = 9;
        for (int i = 0; i <= N; i++) {
            float th = (kPi - t0) + ((t0) - (kPi - t0)) * i / N;
            p.push_back({wx + ra * cosf(th), wy + ra * sinf(th)});
        }
    }
    p.push_back({hl - 0.1f, s.sill});
    p.push_back({hl, s.sill + 0.12f});
    p.push_back({hl, s.noseY - 0.04f});
    p.push_back({hl - 0.05f, s.noseY});
    if (s.van) {
        p.push_back({s.cowlX, s.belt});
    } else {
        p.push_back({hl - 0.5f, s.noseY + 0.05f});
        p.push_back({s.cowlX, s.belt});
    }
    p.push_back({s.deckX, s.belt});
    if (!s.hatch && !s.van) p.push_back({-hl + 0.15f, s.tailY + 0.01f});
    p.push_back({-hl, s.tailY - 0.04f});
    p.push_back({-hl, s.sill + 0.12f});
    return p;
}

std::vector<Vector2> insetPoly(const std::vector<Vector2>& p, float d) {
    int n = (int)p.size();
    std::vector<Vector2> o(n);
    for (int i = 0; i < n; i++) {
        Vector2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
        Vector2 e1 = Vector2Normalize(Vector2Subtract(b, a)), e2 = Vector2Normalize(Vector2Subtract(c, b));
        Vector2 n1 = {-e1.y, e1.x}, n2 = {-e2.y, e2.x};
        Vector2 m = Vector2Normalize(Vector2Add(n1, n2));
        float dd = std::max(Vector2DotProduct(m, n1), 0.35f);
        o[i] = Vector2Add(b, Vector2Scale(m, d / dd));
    }
    return o;
}

// Greenhouse: extrusion whose half width shrinks with height (tumblehome), chamfered.
void greenhouse(MeshBuilder& mb, const CarSpec& s, Color paint) {
    auto hwAt = [&](float y) { return s.hw - 0.03f - (y - s.belt) * s.taper; };
    float b = s.bevel * 0.8f;
    std::vector<Vector2> in = insetPoly(s.house, b);
    std::vector<std::vector<Vector3>> rings;
    auto ring = [&](const std::vector<Vector2>& p, float sign, float off) {
        std::vector<Vector3> r;
        for (auto& v : p) r.push_back({v.x, v.y, sign * (hwAt(v.y) - off)});
        rings.push_back(r);
    };
    ring(in, -1, 0); ring(s.house, -1, b); ring(s.house, 1, b); ring(in, 1, 0);
    mb.loft(rings, paint, true, 50, true, true);
}

// a glass polygon on the greenhouse side (z sign), offset slightly outward
void sideGlass(MeshBuilder& mb, const CarSpec& s, const std::vector<Vector2>& poly, float sign, Color c) {
    auto hwAt = [&](float y) { return s.hw - 0.03f - (y - s.belt) * s.taper + 0.004f; };
    std::vector<int> t = MeshBuilder::triangulate(poly);
    for (size_t i = 0; i + 2 < t.size(); i += 3) {
        Vector2 a = poly[t[i]], b = poly[t[i + 1]], cc = poly[t[i + 2]];
        Vector3 A = {a.x, a.y, sign * hwAt(a.y)}, B = {b.x, b.y, sign * hwAt(b.y)}, C = {cc.x, cc.y, sign * hwAt(cc.y)};
        if (sign > 0) mb.triangle(A, B, C, c);
        else mb.triangle(A, C, B, c);
    }
}

// glass on the front/rear sloped faces of the greenhouse: edge from p0 to p1 (XY), outward normal
void slopeGlass(MeshBuilder& mb, const CarSpec& s, Vector2 p0, Vector2 p1, float t0, float t1, Color c, bool facingFront) {
    auto hwAt = [&](float y) { return s.hw - 0.03f - (y - s.belt) * s.taper; };
    Vector2 d = Vector2Subtract(p1, p0);
    Vector2 n = Vector2Normalize(facingFront ? Vector2{-d.y, d.x} : Vector2{d.y, -d.x});
    if ((facingFront && n.x < 0) || (!facingFront && n.x > 0)) n = Vector2Negate(n);
    Vector2 a = Vector2Add(Vector2Lerp(p0, p1, t0), Vector2Scale(n, 0.006f));
    Vector2 b = Vector2Add(Vector2Lerp(p0, p1, t1), Vector2Scale(n, 0.006f));
    float m = s.bevel + 0.05f;
    Vector3 A0 = {a.x, a.y, -(hwAt(a.y) - m)}, A1 = {a.x, a.y, hwAt(a.y) - m};
    Vector3 B0 = {b.x, b.y, -(hwAt(b.y) - m * 1.2f)}, B1 = {b.x, b.y, hwAt(b.y) - m * 1.2f};
    // orient towards n
    // emit the winding whose normal points along n
    Vector3 nn = Vector3CrossProduct(Vector3Subtract(A1, A0), Vector3Subtract(B1, A0));
    if (nn.x * n.x + nn.y * n.y > 0) mb.quad(A0, A1, B1, B0, c);
    else mb.quad(A0, B0, B1, A1, c);
}

void lightRound(MeshBuilder& mb, Vector3 p, float r, bool emissive, bool front) {
    float sg = front ? 1.0f : -1.0f;
    mb.push(); mb.translate(p.x, p.y, p.z); mb.rotateY(sg * kPi / 2);   // torus axis Z -> X
    mb.mat(xmat(XMat::Chrome));
    mb.torus({0, 0, 0}, r, r * 0.16f, hex(0xd8d8d8), 5, 12);
    mb.pop();
    mb.push(); mb.translate(p.x, p.y, p.z); mb.rotateZ(-sg * kPi / 2);  // lathe axis Y -> X
    mb.mat(emissive ? (gfx::MatId)Mat::Emissive : xmat(XMat::Ceramic));
    mb.lathe({{r * 0.98f, 0.0f}, {r * 0.6f, 0.03f}, {0, 0.035f}}, front ? hex(emissive ? 0xfff6d8 : 0xe8eef0) : hex(0x9a1010), 12, 60);
    mb.pop();
}

void wheelAt(MeshBuilder& mb, Vector3 p, float r) {
    mb.push(); mb.translate(p.x, p.y, p.z); mb.scale(r / 0.31f);
    wheelQ(mb, 0, p.z > 0 ? 1.0f : -1.0f);
    mb.pop();
}

void bodyImpl(MeshBuilder& mb, Color paint, int style, bool emissiveLights) {
    CarSpec s = spec(style);
    const float hl = s.L / 2;
    Color dark = hex(0x111214), trim = hex(0x1c1c1e);
    mb.mat(Mat::PaintedMetal);
    // lower body
    mb.extrude(lowerProfile(s), -s.hw, s.hw, paint, s.bevel, 50);
    // greenhouse (roof + pillars)
    greenhouse(mb, s, paint);
    // underbody + wheel-arch liners
    mb.mat(Mat::Plain);
    mb.box({0, s.sill + 0.03f, 0}, {s.L - 0.3f, 0.06f, 2 * s.hw - 0.1f}, dark);
    for (float wx : {-s.wb / 2, s.wb / 2}) {
        float ra = s.wr + 0.055f;
        float t0 = asinf(std::clamp((s.sill - s.wr) / ra, -1.0f, 1.0f));
        std::vector<Vector3> a, b;
        const int N = 9;
        for (int i = 0; i <= N; i++) {
            float th = (kPi - t0) + (t0 - (kPi - t0)) * i / N;
            a.push_back({wx + ra * cosf(th), s.wr + ra * sinf(th), -s.hw + 0.02f});
            b.push_back({wx + ra * cosf(th), s.wr + ra * sinf(th), s.hw - 0.02f});
        }
        mb.surface({a, b}, dark, false, 60, false);
    }
    // glass
    Color gl = hex(0x1c262c);
    mb.mat(xmat(XMat::GlassDark));
    std::vector<Vector2> win = insetPoly(s.house, s.bevel + 0.05f);
    for (auto& v : win) v.y = std::max(v.y, s.belt + 0.03f);
    sideGlass(mb, s, win, 1, gl);
    sideGlass(mb, s, win, -1, gl);
    const auto& H = s.house;
    // windscreen = edge house[1] -> house[2]; rear = last -> first edges
    slopeGlass(mb, s, H[1], H[2], 0.06f, 0.94f, gl, true);
    if (s.hatch) slopeGlass(mb, s, H[3], H[4], 0.08f, 0.9f, gl, false);
    else if (!s.van) slopeGlass(mb, s, H[3], H[0], 0.06f, 0.9f, gl, false);
    // B pillar (+ C pillar on the van) as painted strips over the glass
    mb.mat(Mat::PaintedMetal);
    auto pillar = [&](float x, float w) {
        float y0 = s.belt, y1 = H[3].y - 0.04f;
        if (s.van) y1 = H[4].y - 0.06f;
        for (float sg : {-1.0f, 1.0f}) {
            float z0 = sg * (s.hw - 0.03f - (y0 - s.belt) * s.taper + 0.008f), z1 = sg * (s.hw - 0.03f - (y1 - s.belt) * s.taper + 0.008f);
            Vector3 a = {x - w / 2, y0, z0}, b = {x + w / 2, y0, z0}, c = {x + w / 2, y1, z1}, d = {x - w / 2, y1, z1};
            if (sg > 0) mb.quad(a, b, c, d, s.van ? paint : trim);
            else mb.quad(b, a, d, c, s.van ? paint : trim);
        }
    };
    if (s.van) { pillar(0.9f, 0.1f); pillar(-0.3f, 0.1f); pillar(-1.3f, 0.1f); }
    else pillar(-0.32f, 0.09f);
    // door seams + handles + side trim
    mb.mat(Mat::Plain);
    std::vector<float> seamsX = s.van ? std::vector<float>{0.95f, 0.15f, -1.0f} : std::vector<float>{0.62f, -0.32f, s.hatch ? -1.5f : -1.27f};
    for (float sg : {-1.0f, 1.0f}) {
        float z = sg * (s.hw + 0.002f);
        for (float x : seamsX) {
            Vector3 a = {x - 0.006f, s.sill + 0.08f, z}, b = {x + 0.006f, s.sill + 0.08f, z}, c = {x + 0.006f, s.belt - 0.06f, z}, d = {x - 0.006f, s.belt - 0.06f, z};
            if (sg > 0) mb.quad(a, b, c, d, hex(0x202020));
            else mb.quad(b, a, d, c, hex(0x202020));
        }
    }
    mb.mat(xmat(XMat::Chrome));
    for (float sg : {-1.0f, 1.0f}) {
        for (float x : {seamsX[0] - 0.16f, seamsX[1] - 0.16f}) mb.bevelBox({x, s.belt - 0.13f, sg * (s.hw + 0.012f)}, {0.13f, 0.03f, 0.025f}, 0.008f, hex(0xc8c8c8));
        if (s.chrome) mb.box({0.1f, s.sill + 0.33f, sg * (s.hw + 0.004f)}, {s.L - 1.1f, 0.025f, 0.008f}, hex(0xd0d0d0));
        // window surround (belt line)
        mb.box({(H[0].x + H[1].x) / 2, s.belt + 0.012f, sg * (s.hw - 0.02f)}, {H[1].x - H[0].x - 0.1f, 0.02f, 0.02f}, hex(0xb8b8b8));
    }
    // mirrors
    mb.mat(Mat::PaintedMetal);
    for (float sg : {-1.0f, 1.0f}) {
        float mx = H[1].x - 0.12f, my = s.belt + 0.1f;
        detail::rod(mb, {mx, my - 0.03f, sg * (s.hw - 0.04f)}, {mx - 0.02f, my, sg * (s.hw + 0.08f)}, 0.025f, trim);
        mb.bevelBox({mx - 0.03f, my + 0.02f, sg * (s.hw + 0.12f)}, {0.05f, 0.09f, 0.14f}, 0.015f, trim);
        mb.mat(xmat(XMat::Chrome));
        mb.box({mx - 0.058f, my + 0.02f, sg * (s.hw + 0.12f)}, {0.004f, 0.07f, 0.11f}, hex(0x9ab0c0));
        mb.mat(Mat::PaintedMetal);
    }
    // grille / front face
    float fy0 = s.sill + 0.2f, fy1 = s.noseY - 0.06f;
    mb.mat(Mat::Plain);
    float gw = s.van ? 0.5f : (s.roundLights ? 0.9f : 1.0f);
    mb.box({hl + 0.004f, (fy0 + fy1) / 2 + 0.03f, 0}, {0.01f, fy1 - fy0 - 0.04f, gw}, dark);
    mb.mat(xmat(XMat::Chrome));
    int bars = s.van ? 6 : 4;
    for (int i = 0; i < bars; i++) {
        float y = fy0 + 0.04f + (fy1 - fy0 - 0.06f) * i / (bars - 1);
        if (s.van) mb.box({hl + 0.012f, (fy0 + fy1) / 2, -gw / 2 + gw * i / (bars - 1)}, {0.012f, fy1 - fy0 - 0.06f, 0.025f}, hex(0xa0a0a0));
        else mb.box({hl + 0.012f, y, 0}, {0.012f, 0.018f, gw}, hex(0xc8c8c8));
    }
    if (!s.van) mb.bevelBox({hl + 0.01f, (fy0 + fy1) / 2 + 0.03f, 0}, {0.02f, fy1 - fy0, gw + 0.04f}, 0.008f, hex(0xc0c0c0));
    // headlights
    float ly = (fy0 + fy1) / 2 + 0.03f;
    if (s.roundLights) {
        float lz = s.van ? s.hw - 0.22f : gw / 2 + 0.17f;
        for (float sg : {-1.0f, 1.0f}) {
            lightRound(mb, {hl + 0.004f, s.van ? s.noseY - 0.16f : ly, sg * lz}, s.van ? 0.1f : 0.09f, emissiveLights, true);
            if (!s.van) lightRound(mb, {hl + 0.004f, ly, sg * (lz + 0.2f)}, 0.07f, emissiveLights, true);
        }
    } else {
        for (float sg : {-1.0f, 1.0f}) {
            mb.mat(xmat(XMat::Chrome));
            mb.bevelBox({hl + 0.006f, ly, sg * (gw / 2 + 0.2f)}, {0.02f, 0.17f, 0.36f}, 0.01f, hex(0xb0b0b0));
            mb.mat(emissiveLights ? (gfx::MatId)Mat::Emissive : xmat(XMat::Ceramic));
            mb.box({hl + 0.016f, ly, sg * (gw / 2 + 0.2f)}, {0.01f, 0.14f, 0.32f}, emissiveLights ? hex(0xfff6d8) : hex(0xe4eaee));
            mb.mat(Mat::Plain);
            mb.box({hl + 0.012f, ly - 0.1f, sg * (gw / 2 + 0.2f)}, {0.01f, 0.04f, 0.3f}, hex(0xe08a20));   // indicator
        }
    }
    // rear lights
    float ry = s.van ? s.sill + 0.45f : s.tailY - 0.14f;
    for (float sg : {-1.0f, 1.0f}) {
        mb.mat(Mat::Plain);
        float w = s.van ? 0.12f : 0.34f;
        float z = sg * (s.hw - 0.08f - w / 2);
        mb.bevelBox({-hl - 0.008f, ry, z}, {0.02f, 0.16f, w + 0.03f}, 0.006f, hex(0x202020));
        mb.mat(emissiveLights ? (gfx::MatId)Mat::Emissive : xmat(XMat::Ceramic));
        mb.box({-hl - 0.016f, ry + 0.02f, z + sg * w * 0.16f}, {0.01f, 0.1f, w * 0.66f}, hex(emissiveLights ? 0xb01818 : 0x9a1414));
        mb.mat(Mat::Plain);
        mb.box({-hl - 0.016f, ry + 0.02f, z - sg * w * 0.34f}, {0.01f, 0.1f, w * 0.3f}, hex(0xd8801c));
    }
    // bumpers
    mb.mat(s.chrome ? xmat(XMat::Chrome) : (gfx::MatId)Mat::Plain);
    Color bc = s.chrome ? hex(0xd0d0d0) : hex(0x1c1c1c);
    for (float sg : {-1.0f, 1.0f}) {
        float x = sg * (hl + 0.05f);
        mb.bevelBox({x, s.sill + 0.12f, 0}, {0.1f, 0.12f, 2 * s.hw - 0.04f}, 0.035f, bc);
        for (float zz : {-1.0f, 1.0f}) mb.bevelBox({x - sg * 0.12f, s.sill + 0.12f, zz * (s.hw - 0.03f)}, {0.26f, 0.12f, 0.08f}, 0.03f, bc);
        if (s.chrome && style == 1)
            for (float zz : {-0.35f, 0.35f}) mb.bevelBox({x + sg * 0.02f, s.sill + 0.22f, zz}, {0.08f, 0.14f, 0.07f}, 0.025f, bc);   // fangs
    }
    // number plates
    mb.mat(tex::signMaterial("А 123 ВС", Color{238, 238, 232, 255}, Color{20, 20, 20, 255}, 192, 48, false, true));
    mb.push(); mb.translate(hl + 0.11f, s.sill + 0.12f, 0); mb.rotateY(kPi / 2);
    mb.boxLabel({0, 0, 0}, {0.46f, 0.1f, 0.01f}, WHITE);
    mb.pop();
    mb.push(); mb.translate(-hl - 0.07f, s.tailY - 0.3f > s.sill + 0.25f ? s.tailY - 0.32f : s.sill + 0.3f, 0); mb.rotateY(-kPi / 2);
    mb.boxLabel({0, 0, 0}, {0.46f, 0.1f, 0.01f}, WHITE);
    mb.pop();
    // exhaust, antenna, wipers
    mb.mat(Mat::RustMetal);
    cylX(mb, {-hl - 0.02f, s.sill + 0.02f, -s.hw * 0.55f}, 0.025f, 0.3f, hex(0x4a4440), 8, true);
    mb.mat(Mat::Plain);
    if (!s.van) detail::rod(mb, {H[1].x + 0.05f, s.belt, s.hw - 0.08f}, {H[1].x - 0.1f, s.belt + 0.75f, s.hw - 0.12f}, 0.006f, hex(0x222222));
    for (float zz : {-0.3f, 0.25f}) {
        Vector2 b = Vector2Lerp(H[1], H[2], 0.05f);
        detail::rod(mb, {b.x + 0.02f, b.y + 0.01f, zz}, {b.x - 0.08f, b.y + 0.16f, zz + 0.38f}, 0.012f, hex(0x151515));
    }
    if (s.van) {   // roof gutter strip + spare wheel at the back
        mb.mat(Mat::PaintedMetal);
        for (float sg : {-1.0f, 1.0f}) mb.box({-0.2f, H[3].y - 0.06f, sg * (s.hw - 0.03f - (H[3].y - s.belt) * s.taper + 0.02f)}, {3.6f, 0.03f, 0.03f}, shade(paint, 0.8f));
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({-hl - 0.004f, 1.35f, 0.35f}, {0.02f, 0.9f, 0.04f}, 0.01f, trim);   // door handle bar
    }
}

}  // namespace

void carBodyStyled(MeshBuilder& mb, Color paint, int style) { bodyImpl(mb, paint, style, false); }

void carBody(MeshBuilder& mb, Color paint) {
    // drivable car: style 0 with glowing lamps; wheels are drawn by the game at x ±1.4, z ±0.88
    // — the body is widened slightly so the tyres sit under the arches
    mb.push(); mb.scale(1, 1, 1.08f);
    bodyImpl(mb, paint, 0, true);
    mb.pop();
}

// q = 1: full quality (drivable car), q = 0: parked cars (fewer segments, outer face only)
void wheelQ(MeshBuilder& mb, int q, float outer) {
    // tyre (r 0.31, width 0.19) + steel rim with dish, hub cap and nuts. The full-quality wheel
    // is symmetric so one mesh works on both sides of the drivable car.
    mb.push();
    mb.rotateX(kPi / 2);   // lathe axis Y -> wheel axis Z
    mb.mat(xmat(XMat::Rubber));
    Color t = hex(0x161616);
    int seg = q ? 16 : 10;
    if (q) mb.lathe({{0.2f, -0.085f}, {0.255f, -0.095f}, {0.29f, -0.088f}, {0.308f, -0.065f}, {0.312f, 0.0f}, {0.308f, 0.065f}, {0.29f, 0.088f},
                     {0.255f, 0.095f}, {0.2f, 0.085f}}, t, seg, 40);
    else mb.lathe({{0.2f, -0.085f}, {0.28f, -0.092f}, {0.308f, -0.06f}, {0.308f, 0.06f}, {0.28f, 0.092f}, {0.2f, 0.085f}}, t, seg, 40);
    Color rim = hex(0x5e6062);
    for (float sg : {-1.0f, 1.0f}) {
        if (!q && sg != outer) {   // inner face: flat dark disc
            mb.mat(Mat::Plain);
            mb.cylinder({0, sg * 0.07f, 0}, 0.2f, 0.2f, 0.01f, hex(0x0c0c0c), seg, true);
            continue;
        }
        mb.mat(Mat::PaintedMetal);
        std::vector<Vector2> p = q ? std::vector<Vector2>{{0.205f, 0.072f}, {0.19f, 0.058f}, {0.15f, 0.05f}, {0.1f, 0.066f}, {0.075f, 0.068f}}
                                   : std::vector<Vector2>{{0.205f, 0.072f}, {0.17f, 0.052f}, {0.1f, 0.066f}, {0.075f, 0.068f}};
        if (sg < 0) { for (auto& v : p) v.y = -v.y; std::reverse(p.begin(), p.end()); }
        mb.lathe(p, rim, seg, 45);
        mb.mat(xmat(XMat::Chrome));
        std::vector<Vector2> hub = {{0.078f, sg * 0.066f}, {0.06f, sg * 0.09f}, {0.0f, sg * 0.1f}};
        if (sg < 0) std::reverse(hub.begin(), hub.end());
        mb.lathe(hub, hex(0xb8b8b8), q ? 10 : 8, 60);
        if (q) {
            mb.mat(Mat::PaintedMetal);
            for (int i = 0; i < 4; i++) {
                float a = i * kPi / 2 + 0.785f;
                mb.cylinder({cosf(a) * 0.115f, sg * 0.06f, sinf(a) * 0.115f}, 0.011f, 0.011f, 0.02f, hex(0x6a6a6a), 6);
            }
        }
    }
    mb.pop();
}

void wheel(MeshBuilder& mb) { wheelQ(mb, 1, 1); }

void carStyled(MeshBuilder& mb, Color paint, int style) {
    CarSpec s = spec(style);
    bodyImpl(mb, paint, style, false);
    for (float x : {-s.wb / 2, s.wb / 2})
        for (float z : {-s.wheelZ, s.wheelZ}) wheelAt(mb, {x, s.wr, z}, s.wr);
}

void car(MeshBuilder& mb, Color paint) {
    unsigned h = paint.r * 31u + paint.g * 17u + paint.b * 7u;
    int style = (int)(h % 7u);
    style = style < 3 ? 0 : style < 5 ? 1 : style < 6 ? 2 : 3;
    carStyled(mb, paint, style);
}

void bus(MeshBuilder& mb, Color paint) {
    // city bus (rounded box body, window band, doors), length 11
    const float L = 11, hw = 1.25f, H = 2.95f, sill = 0.38f;
    mb.mat(Mat::PaintedMetal);
    std::vector<Vector2> prof = {{-L / 2 + 0.2f, sill}, {L / 2 - 0.2f, sill}, {L / 2, sill + 0.3f}, {L / 2, H - 0.4f}, {L / 2 - 0.3f, H}, {-L / 2 + 0.2f, H}, {-L / 2, H - 0.3f}, {-L / 2, sill + 0.3f}};
    mb.extrude(prof, -hw, hw, paint, 0.14f, 50);
    mb.mat(xmat(XMat::GlassDark));
    for (float sg : {-1.0f, 1.0f}) {
        Vector3 a = {-L / 2 + 0.5f, 1.35f, sg * (hw + 0.004f)}, b = {L / 2 - 0.6f, 1.35f, sg * (hw + 0.004f)}, c = {L / 2 - 0.6f, 2.55f, sg * (hw + 0.004f)}, d = {-L / 2 + 0.5f, 2.55f, sg * (hw + 0.004f)};
        if (sg > 0) mb.quad(a, b, c, d, hex(0x1c262c));
        else mb.quad(b, a, d, c, hex(0x1c262c));
    }
    mb.quad({L / 2 + 0.004f, 1.1f, hw - 0.15f}, {L / 2 + 0.004f, 1.1f, -hw + 0.15f}, {L / 2 + 0.004f, 2.6f, -hw + 0.15f}, {L / 2 + 0.004f, 2.6f, hw - 0.15f}, hex(0x1c262c));
    mb.mat(Mat::PaintedMetal);
    for (int i = 0; i < 6; i++) mb.box({-L / 2 + 0.5f + i * (L - 1.1f) / 5, 1.95f, hw + 0.01f}, {0.08f, 1.2f, 0.01f}, shade(paint, 0.7f));
    for (float x : {-3.5f, 3.5f})
        for (float z : {-1.0f, 1.0f}) wheelAt(mb, {x, 0.45f, z * 1.08f}, 0.45f);
}

}  // namespace models
