// Buildings: Soviet panel blocks (5- and 9-storey), shop pavilions, shelter entrances, garages,
// hospital. Architecture uses world-space planar UVs (MeshBuilder::worldUV) so wall textures
// keep the same texel density everywhere and line up across pieces.
#include "models/models.h"
#include "models/detail.h"
#include "tex/texgen.h"
#include <algorithm>
#include <cmath>

namespace models {
using gfx::Mat;
using namespace detail;

namespace {

struct Hole { float x0, x1, y0, y1; };

// Wall in the local z = 0 plane (facing +Z) covering [x0,x1]x[y0,y1] minus rectangular holes.
void wallWithHoles(MeshBuilder& mb, float x0, float x1, float y0, float y1, const std::vector<Hole>& holes, Color col) {
    const float e = 1e-3f;
    std::vector<float> ys = {y0, y1};
    for (auto& h : holes) {
        if (h.y0 > y0 + e && h.y0 < y1 - e) ys.push_back(h.y0);
        if (h.y1 > y0 + e && h.y1 < y1 - e) ys.push_back(h.y1);
    }
    std::sort(ys.begin(), ys.end());
    ys.erase(std::unique(ys.begin(), ys.end(), [&](float a, float b) { return fabsf(a - b) < e; }), ys.end());
    for (size_t i = 0; i + 1 < ys.size(); i++) {
        float ya = ys[i], yb = ys[i + 1];
        std::vector<std::pair<float, float>> cov;
        for (auto& h : holes)
            if (h.y0 <= ya + e && h.y1 >= yb - e && h.x1 > x0 && h.x0 < x1) cov.push_back({std::max(h.x0, x0), std::min(h.x1, x1)});
        std::sort(cov.begin(), cov.end());
        float x = x0;
        for (auto& c : cov) {
            if (c.first > x + e) mb.quad({x, ya, 0}, {c.first, ya, 0}, {c.first, yb, 0}, {x, yb, 0}, col);
            x = std::max(x, c.second);
        }
        if (x < x1 - e) mb.quad({x, ya, 0}, {x1, ya, 0}, {x1, yb, 0}, {x, yb, 0}, col);
    }
}

// Inner faces of a rectangular opening from z = 0 back to z = zb (< 0).
void reveals(MeshBuilder& mb, const Hole& h, float zb, Color c, bool bottom = true) {
    mb.quad({h.x0, h.y0, 0}, {h.x0, h.y0, zb}, {h.x0, h.y1, zb}, {h.x0, h.y1, 0}, c);
    mb.quad({h.x1, h.y0, zb}, {h.x1, h.y0, 0}, {h.x1, h.y1, 0}, {h.x1, h.y1, zb}, c);
    mb.quad({h.x0, h.y1, zb}, {h.x1, h.y1, zb}, {h.x1, h.y1, 0}, {h.x0, h.y1, 0}, c);
    if (bottom) mb.quad({h.x0, h.y0, 0}, {h.x1, h.y0, 0}, {h.x1, h.y0, zb}, {h.x0, h.y0, zb}, c);
}

struct WinStyle {
    Color frame = {230, 230, 226, 255};
    Color glass = {40, 52, 62, 255};
    bool lit = false;
    bool grille = false;
    bool sill = true;
    int type = 0;   // 0: two sashes + fortochka, 1: single pane + transom (stairwell), 2: door (balcony)
};

void windowUnit(MeshBuilder& mb, const Hole& h, gfx::MatId wallMat, Color wallCol, const WinStyle& s) {
    const float fz = -0.10f, fw = 0.065f, fd = 0.06f;
    mb.mat(wallMat);
    reveals(mb, h, fz - 0.02f, shade(wallCol, 0.78f), true);
    bool w = mb.worldUV(false);
    // glass (opaque, glossy; lit variant glows at night)
    mb.mat(xmat(s.lit ? XMat::GlassLit : XMat::GlassDark));
    mb.quad({h.x0, h.y0, fz - 0.015f}, {h.x1, h.y0, fz - 0.015f}, {h.x1, h.y1, fz - 0.015f}, {h.x0, h.y1, fz - 0.015f}, s.glass);
    // frame
    mb.mat(Mat::PaintedMetal);
    float W = h.x1 - h.x0, H = h.y1 - h.y0, xm = (h.x0 + h.x1) / 2, ym = (h.y0 + h.y1) / 2;
    mb.boxFaces({h.x0 + fw / 2, ym, fz}, {fw, H, fd}, 16 | 1, s.frame);
    mb.boxFaces({h.x1 - fw / 2, ym, fz}, {fw, H, fd}, 16 | 2, s.frame);
    mb.boxFaces({xm, h.y1 - fw / 2, fz}, {W - 2 * fw, fw, fd}, 16 | 8, s.frame);
    mb.boxFaces({xm, h.y0 + fw / 2, fz}, {W - 2 * fw, fw, fd}, 16 | 4, s.frame);
    if (s.type == 0) {
        float xs = h.x0 + W * 0.52f;
        mb.boxFaces({xs, ym, fz + 0.005f}, {fw * 1.3f, H - 2 * fw, fd}, 16 | 1 | 2, s.frame);
        float yt = h.y0 + H * 0.7f;
        mb.boxFaces({(xs + h.x1) / 2, yt, fz + 0.004f}, {h.x1 - xs - fw, fw, fd}, 16 | 4 | 8, s.frame);
    } else if (s.type == 1) {
        float yt = h.y0 + H * 0.68f;
        mb.boxFaces({xm, yt, fz + 0.004f}, {W - 2 * fw, fw, fd}, 16 | 4 | 8, s.frame);
    } else {
        float yt = h.y0 + H * 0.45f;   // balcony door: lower panel
        mb.boxFaces({xm, (h.y0 + yt) / 2, fz + 0.003f}, {W - 2 * fw, yt - h.y0 - fw, 0.03f}, 16, s.frame);
        mb.boxFaces({xm, yt, fz + 0.004f}, {W - 2 * fw, fw, fd}, 16 | 4 | 8, s.frame);
    }
    // galvanised outer sill
    if (s.sill) mb.boxFaces({xm, h.y0 - 0.015f, -0.02f}, {W + 0.08f, 0.03f, 0.2f}, 16 | 4, hex(0x9a9e9e));
    if (s.grille) {
        Color g = hex(0x2a2a2a);
        for (int i = 1; i < 5; i++) mb.boxFaces({h.x0 + W * i / 5.0f, ym, 0.05f}, {0.025f, H + 0.1f, 0.025f}, 16 | 1 | 2, g);
        for (float t : {0.08f, 0.5f, 0.92f}) mb.boxFaces({xm, h.y0 + H * t, 0.07f}, {W + 0.1f, 0.025f, 0.025f}, 16 | 4 | 8, g);
    }
    mb.worldUV(w);
}

Color glassColor(Rng& r, bool lit) {
    static const unsigned dark[5] = {0x26323c, 0x2e3a40, 0x3a3630, 0x303c34, 0x22282e};
    static const unsigned warm[6] = {0x9a7448, 0xa08868, 0xa06a3a, 0x8a909a, 0xa0825a, 0x7a849a};   // curtains by day, glow at night
    return hex(lit ? warm[r.i(0, 5)] : dark[r.i(0, 4)]);
}

Color frameColor(Rng& r) {
    static const unsigned fc[5] = {0xeceae4, 0xe6e4de, 0xd8cfc0, 0x7a5a3c, 0xf2f2ee};
    return hex(fc[r.i(0, 4)]);
}

void airCon(MeshBuilder& mb, Vector3 p) {
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({p.x, p.y, p.z + 0.15f}, {0.78f, 0.52f, 0.28f}, 0.02f, hex(0xe4e4e0));
    mb.mat(Mat::Plain);
    mb.push(); mb.translate(p.x + 0.12f, p.y, p.z + 0.292f); mb.rotateX(kPi / 2);
    mb.cylinder({0, 0, 0}, 0.19f, 0.19f, 0.01f, hex(0x3a3c3e), 12, true);
    mb.pop();
    for (int i = 0; i < 4; i++) mb.boxFaces({p.x + 0.12f, p.y - 0.14f + i * 0.095f, p.z + 0.30f}, {0.4f, 0.012f, 0.012f}, 16 | 4, hex(0xcacac6));
    mb.mat(Mat::RustMetal);
    for (float s : {-0.3f, 0.3f}) mb.boxFaces({p.x + s, p.y - 0.29f, p.z + 0.16f}, {0.04f, 0.04f, 0.34f}, 16 | 4 | 8 | 1 | 2, hex(0x5a5a58));
}

void satDish(MeshBuilder& mb, Vector3 p, float yaw, float r) {
    mb.push(); mb.translate(p.x, p.y, p.z); mb.rotateY(yaw);
    mb.mat(Mat::PaintedMetal);
    mb.boxFaces({0, 0, 0.12f}, {0.04f, 0.04f, 0.24f}, 63, hex(0x6a6a6a));   // wall arm
    mb.push(); mb.translate(0, 0.02f, 0.26f); mb.rotateX(kPi / 2 - 0.45f);
    mb.lathe({{0, -0.0f}, {r * 0.5f, 0.02f * r / 0.3f}, {r, 0.09f * r / 0.3f}, {r * 0.97f, 0.075f * r / 0.3f}, {r * 0.48f, 0.005f}, {0, -0.015f}}, hex(0xdedcd6), 12, 40);
    mb.pop();
    detail::rod(mb, {0, -0.08f, 0.3f}, {0, 0.05f, 0.62f}, 0.015f, hex(0x8a8a8a));
    mb.mat(Mat::Plain);
    mb.box({0, 0.07f, 0.64f}, {0.05f, 0.06f, 0.08f}, hex(0x2a2a2a));
    mb.pop();
}

// laundry line across a balcony (local: along X at height y, z)
void laundry(MeshBuilder& mb, float x0, float x1, float y, float z, Rng& r) {
    mb.mat(Mat::Plain);
    mb.boxFaces({(x0 + x1) / 2, y, z}, {x1 - x0, 0.01f, 0.01f}, 16 | 4 | 8 | 32, hex(0xcccccc));
    mb.mat(Mat::Fabric);
    static const unsigned cl[8] = {0xe8e8e8, 0x7a9ac8, 0xd85a5a, 0xf0d070, 0x6aa86a, 0xffffff, 0xc89ac8, 0x5a5a6a};
    float x = x0 + 0.1f;
    while (x < x1 - 0.3f) {
        float wdt = r.range(0.25f, 0.6f), hh = r.range(0.3f, 0.7f);
        if (x + wdt > x1 - 0.05f) break;
        mb.boxFaces({x + wdt / 2, y - hh / 2, z + r.range(-0.02f, 0.02f)}, {wdt, hh, 0.02f}, 16 | 32, hex(cl[r.i(0, 7)]));
        x += wdt + r.range(0.05f, 0.25f);
    }
}

// Balcony in facade-local space: wall at z = 0, slab top at y, centred at x, width w, depth d.
void balcony(MeshBuilder& mb, float x, float y, float w, float d, float storeyH, int type, bool top, Rng& r, Color wallCol) {
    bool wu = mb.worldUV(true);
    mb.mat(Mat::Concrete);
    mb.boxFaces({x, y - 0.08f, d / 2}, {w, 0.16f, d}, 1 | 2 | 4 | 8 | 16, hex(0xa8a49a));
    static const unsigned panelCols[6] = {0xdad6cc, 0xb8c8d0, 0xa8b89a, 0xd8c8a8, 0xc8c0b8, 0x8a9aa8};
    Color pc = hex(panelCols[r.i(0, 5)]);
    const float ph = 1.0f, t = 0.05f;
    if (type == 1) {   // open metal railing
        mb.worldUV(false);
        mb.mat(Mat::PaintedMetal);
        Color rc = hex(r.chance(0.5f) ? 0x3a3a38 : 0x5a6a5a);
        mb.boxFaces({x, y + ph, d - 0.03f}, {w, 0.05f, 0.05f}, 4 | 8 | 16 | 32, rc);
        mb.boxFaces({x, y + 0.12f, d - 0.03f}, {w, 0.04f, 0.04f}, 4 | 16 | 32, rc);
        for (float s : {-1.0f, 1.0f}) mb.boxFaces({x + s * (w / 2 - 0.03f), y + ph, d / 2}, {0.05f, 0.05f, d}, 1 | 2 | 4 | 8, rc);
        int n = (int)(w / 0.2f);
        for (int i = 1; i < n; i++) mb.boxFaces({x - w / 2 + w * i / n, y + ph / 2, d - 0.03f}, {0.022f, ph, 0.022f}, 16 | 32 | 1 | 2, rc);
        for (float s : {-1.0f, 1.0f})
            for (int i = 1; i < 4; i++) mb.boxFaces({x + s * (w / 2 - 0.03f), y + ph / 2, d * i / 6}, {0.022f, ph, 0.022f}, 1 | 2 | 16 | 32, rc);
    } else {   // panel parapet (asbestos-cement / painted)
        mb.mat(Mat::Plaster);
        mb.boxFaces({x, y + ph / 2, d - t / 2}, {w, ph, t}, 16 | 32 | 1 | 2 | 8, pc);
        for (float s : {-1.0f, 1.0f}) mb.boxFaces({x + s * (w / 2 - t / 2), y + ph / 2, d / 2 - 0.005f}, {t, ph, d - 0.06f}, 1 | 2 | 8, shade(pc, 0.95f));
        mb.mat(Mat::PaintedMetal);
        mb.boxFaces({x, y + ph + 0.015f, d - t / 2}, {w + 0.02f, 0.03f, t + 0.03f}, 4 | 8 | 16 | 32, hex(0x6a6e70));
        for (float s : {-1.0f, 1.0f}) mb.boxFaces({x + s * (w / 2 - t / 2), y + ph + 0.015f, d / 2}, {t + 0.03f, 0.03f, d - 0.05f}, 4 | 1 | 2, hex(0x6a6e70));
    }
    mb.worldUV(false);
    if (type == 2) {   // glazed: frames + glass up to the next slab
        float gy0 = y + ph + 0.03f, gy1 = y + storeyH - 0.2f;
        if (top) gy1 = y + 2.3f;
        Color fc = frameColor(r);
        mb.mat(xmat(XMat::GlassDark));
        Color gc = glassColor(r, false);
        mb.quad({x - w / 2 + 0.03f, gy0, d - 0.02f}, {x + w / 2 - 0.03f, gy0, d - 0.02f}, {x + w / 2 - 0.03f, gy1, d - 0.02f}, {x - w / 2 + 0.03f, gy1, d - 0.02f}, gc);
        mb.quad({x + w / 2 - 0.02f, gy0, d - 0.02f}, {x + w / 2 - 0.02f, gy0, 0.02f}, {x + w / 2 - 0.02f, gy1, 0.02f}, {x + w / 2 - 0.02f, gy1, d - 0.02f}, gc);
        mb.quad({x - w / 2 + 0.02f, gy0, 0.02f}, {x - w / 2 + 0.02f, gy0, d - 0.02f}, {x - w / 2 + 0.02f, gy1, d - 0.02f}, {x - w / 2 + 0.02f, gy1, 0.02f}, gc);
        mb.mat(Mat::PaintedMetal);
        int n = 3;
        for (int i = 0; i <= n; i++) mb.boxFaces({x - w / 2 + 0.03f + (w - 0.06f) * i / n, (gy0 + gy1) / 2, d}, {0.05f, gy1 - gy0, 0.05f}, 16 | 1 | 2, fc);
        mb.boxFaces({x, gy1, d}, {w, 0.06f, 0.06f}, 16 | 4 | 8, fc);
        mb.boxFaces({x, gy0 + 0.02f, d}, {w, 0.05f, 0.06f}, 16 | 4, fc);
        for (float s : {-1.0f, 1.0f}) mb.boxFaces({x + s * (w / 2), (gy0 + gy1) / 2, d / 2}, {0.05f, gy1 - gy0, 0.05f}, 1 | 2 | 16, fc);
        if (top) {   // corrugated sheet roof over the top-floor balcony
            mb.mat(Mat::RustMetal);
            mb.push(); mb.translate(x, gy1 + 0.12f, d / 2 + 0.05f); mb.rotateX(0.18f);
            mb.box({0, 0, 0}, {w + 0.1f, 0.03f, d + 0.25f}, hex(0x8a8e8a));
            mb.pop();
        }
    } else if (r.chance(0.55f)) {
        laundry(mb, x - w / 2 + 0.1f, x + w / 2 - 0.1f, y + 1.75f, d * 0.55f, r);
    }
    if (r.chance(0.18f)) {   // boxes / sledge / jars stacked on the balcony
        mb.mat(Mat::CrateWood);
        mb.boxFaces({x + r.range(-0.6f, 0.6f), y + 0.2f, d * 0.4f}, {0.5f, 0.4f, 0.4f}, 1 | 2 | 4 | 16 | 32, hex(0xa08a6a));
    }
    mb.worldUV(wu);
    (void)wallCol;
}

// Seam strips (sealed joints between panels) on a facade: z = 0 wall, strips protrude 2.5 cm
void seams(MeshBuilder& mb, float x0, float x1, float y0, float y1, const std::vector<float>& xs, const std::vector<float>& ys, Color c) {
    for (float y : ys) mb.boxFaces({(x0 + x1) / 2, y, 0.0125f}, {x1 - x0, 0.045f, 0.025f}, 16 | 4 | 8, c);
    for (float x : xs) mb.boxFaces({x, (y0 + y1) / 2, 0.0125f}, {0.045f, y1 - y0, 0.025f}, 16 | 1 | 2, c);
}

void drainpipeAt(MeshBuilder& mb, float x, float top, float z) {
    Color g = hex(0x8c9092);
    mb.mat(Mat::PaintedMetal);
    mb.push(); mb.translate(x, top - 0.55f, z);
    mb.lathe({{0.05f, -0.05f}, {0.07f, 0.0f}, {0.17f, 0.2f}, {0.17f, 0.3f}}, g, 6, 40);   // funnel
    mb.pop();
    mb.pipe({{x, top - 0.6f, z}, {x, 0.55f, z}, {x, 0.25f, z + 0.25f}, {x, 0.2f, z + 0.4f}}, 0.06f, g, 6, false, 0.15f);
    for (float y = 1.5f; y < top - 1; y += 2.8f) mb.boxFaces({x, y, z - 0.08f}, {0.16f, 0.04f, 0.1f}, 63, hex(0x5a5e60));   // clamps
}

void tvAntenna(MeshBuilder& mb, Vector3 p, float h, float yaw) {
    Color c = hex(0x6a6a66);
    mb.mat(Mat::RustMetal);
    detail::rod(mb, p, {p.x, p.y + h, p.z}, 0.04f, c);
    mb.push(); mb.translate(p.x, p.y + h * 0.85f, p.z); mb.rotateY(yaw);
    detail::rod(mb, {0, 0, -0.9f}, {0, 0, 0.9f}, 0.025f, c);
    for (int i = 0; i < 6; i++) {
        float z = -0.8f + i * 0.32f, wdt = 0.55f - i * 0.05f;
        detail::rod(mb, {-wdt, 0, z}, {wdt, 0, z}, 0.015f, c);
    }
    mb.pop();
    for (float a : {0.5f, 2.6f, 4.7f}) detail::rod(mb, {p.x, p.y + h * 0.6f, p.z}, {p.x + cosf(a) * 1.2f, p.y + 0.05f, p.z + sinf(a) * 1.2f}, 0.008f, hex(0x9a9a9a));
}

void ventShaft(MeshBuilder& mb, Vector3 p, float w, float d, float h) {
    mb.mat(Mat::Brick);
    mb.box({p.x, p.y + h / 2, p.z}, {w, h, d}, hex(0xb07a5e));
    mb.mat(Mat::Concrete);
    mb.bevelBox({p.x, p.y + h + 0.05f, p.z}, {w + 0.16f, 0.08f, d + 0.16f}, 0.015f, hex(0x9a968c));
    for (float s : {-1.0f, 1.0f}) mb.box({p.x + s * (w / 2 - 0.08f), p.y + h + 0.22f, p.z}, {0.12f, 0.26f, 0.12f}, hex(0x8a867c));
    mb.bevelBox({p.x, p.y + h + 0.38f, p.z}, {w + 0.24f, 0.07f, d + 0.24f}, 0.015f, hex(0x9a968c));
}

}  // namespace

// =====================================================================================
// Panel block
// =====================================================================================

void panelBlock(MeshBuilder& mb, float w, float h, float d, Color wall, bool entrance, unsigned seed) {
    Rng r(seed + 17);
    const float plinth = 1.2f, fh = 2.8f;
    int floors = std::max(2, (int)std::lround((h - plinth - 0.8f) / fh));
    bool tall = (seed % 5u) == 1u;   // some blocks are 9-storey
    if (tall) floors = 9;
    const float top = plinth + floors * fh;          // roof slab level
    const int bays = std::max(3, 2 * (int)std::lround(w / 5.2f) + 1);
    const float bw = w / bays;
    const int mid = bays / 2;
    const gfx::MatId wallMat = (gfx::MatId)Mat::Concrete;
    const Color seamCol = shade(wall, 0.72f);
    Color wallC = wall;
    const float litShare = 0.35f;
    bool grilleGround = r.chance(0.6f);
    Color doorCol = hex(std::vector<unsigned>{0x3b2a1e, 0x2e4a3a, 0x4a4a4e, 0x6a2a22}[r.i(0, 3)]);

    mb.push();
    bool wu = mb.worldUV(true);

    // ------------------------------------------------- facades (front +Z, back -Z)
    for (int side = 0; side < 2; side++) {
        bool front = side == 0;
        mb.push();
        if (front) mb.translate(0, 0, d / 2);
        else { mb.translate(0, 0, -d / 2); mb.rotateY(kPi); }
        std::vector<Hole> holes;
        struct Win { Hole h; WinStyle s; };
        std::vector<Win> wins;
        std::vector<std::pair<float, float>> balconies;   // (x, slab y)
        std::vector<int> balconyType;
        for (int f = 0; f < floors; f++) {
            float yf = plinth + f * fh;
            for (int b = 0; b < bays; b++) {
                float cx = -w / 2 + bw * (b + 0.5f);
                if (front && b == mid) continue;   // stairwell column
                bool balc = !front && f > 0 && ((b + (int)(seed % 2u)) % 2 == 0) && b != 0 && b != bays - 1;
                if (tall && front && f > 0 && (b == 1 || b == bays - 2)) balc = true;
                WinStyle s;
                s.frame = frameColor(r);
                s.lit = r.chance(litShare);
                s.glass = glassColor(r, s.lit);
                s.grille = f == 0 && grilleGround;
                if (balc) {
                    Hole door = {cx - 1.05f, cx - 0.3f, yf + 0.06f, yf + 2.2f};
                    Hole win = {cx - 0.2f, cx + 1.0f, yf + 0.85f, yf + 2.2f};
                    WinStyle ds = s; ds.type = 2; ds.sill = false;
                    wins.push_back({door, ds});
                    wins.push_back({win, s});
                    holes.push_back(door);
                    holes.push_back(win);
                    balconies.push_back({cx, yf});
                    int t = r.chance(0.35f) ? 2 : r.chance(0.3f) ? 1 : 0;
                    balconyType.push_back(t);
                } else {
                    Hole hw = {cx - 0.72f, cx + 0.72f, yf + 0.85f, yf + 2.3f};
                    wins.push_back({hw, s});
                    holes.push_back(hw);
                }
            }
            if (front) {   // stairwell windows at the landings (between floors)
                float cx = -w / 2 + bw * (mid + 0.5f);
                if (f >= 1) {
                    float y0 = plinth + f * fh - 1.4f + 1.15f;
                    Hole hw = {cx - 0.6f, cx + 0.6f, y0, y0 + 1.15f};
                    WinStyle s; s.type = 1; s.frame = hex(0xd8d4c8); s.lit = true; s.glass = hex(0x8a9a80);
                    wins.push_back({hw, s});
                    holes.push_back(hw);
                }
            }
        }
        // entrance door opening through plinth and ground floor
        Hole doorH = {-0.8f, 0.8f, 0.3f, 2.55f};
        if (front && entrance) holes.push_back(doorH);
        // main wall above the plinth (+ the part of the plinth zone behind the door)
        mb.mat(wallMat);
        wallWithHoles(mb, -w / 2, w / 2, plinth, top, holes, wallC);
        for (auto& wi : wins) windowUnit(mb, wi.h, wallMat, wallC, wi.s);
        mb.mat(wallMat);
        // panel seams
        std::vector<float> sx, sy;
        for (int b = 1; b < bays; b++) sx.push_back(-w / 2 + bw * b);
        for (int f = 1; f < floors; f++) sy.push_back(plinth + f * fh);
        seams(mb, -w / 2, w / 2, plinth, top, sx, sy, seamCol);
        // plinth (slightly proud) with basement vents and the door gap
        mb.push(); mb.translate(0, 0, 0.07f);
        std::vector<Hole> ph;
        for (int b = 0; b < bays; b++) {
            float cx = -w / 2 + bw * (b + 0.5f);
            if (front && b == mid) continue;
            if (b % 2 == 0) ph.push_back({cx - 0.22f, cx + 0.22f, 0.45f, 0.72f});
        }
        if (front && entrance) ph.push_back({-0.8f, 0.8f, 0.3f, plinth});
        Color plc = hex(0x8a857c);
        wallWithHoles(mb, -w / 2 - 0.07f, w / 2 + 0.07f, 0, plinth, ph, plc);
        for (auto& v : ph) {
            if (v.x1 - v.x0 > 1.0f) {   // door gap: side reveals only
                mb.quad({v.x0, v.y0, 0}, {v.x0, v.y0, -0.07f}, {v.x0, v.y1, -0.07f}, {v.x0, v.y1, 0}, shade(plc, 0.8f));
                mb.quad({v.x1, v.y0, -0.07f}, {v.x1, v.y0, 0}, {v.x1, v.y1, 0}, {v.x1, v.y1, -0.07f}, shade(plc, 0.8f));
                continue;
            }
            reveals(mb, v, -0.2f, shade(plc, 0.6f));
            mb.mat(Mat::Plain);
            mb.quad({v.x0, v.y0, -0.2f}, {v.x1, v.y0, -0.2f}, {v.x1, v.y1, -0.2f}, {v.x0, v.y1, -0.2f}, hex(0x101010));
            mb.mat(wallMat);
        }
        mb.boxFaces({0, plinth + 0.02f, 0.03f}, {w + 0.16f, 0.05f, 0.1f}, 16 | 4 | 8 | 1 | 2, hex(0x9a9690));   // plinth drip
        mb.pop();
        // balconies
        for (size_t i = 0; i < balconies.size(); i++)
            balcony(mb, balconies[i].first, balconies[i].second, bw - 0.12f, 1.1f, fh, balconyType[i],
                    balconies[i].second > top - fh - 0.1f, r, wallC);
        // air conditioners and satellite dishes on random windows
        int acs = 0, dishes = 0;
        for (auto& wi : wins) {
            if (wi.s.type == 0 && wi.h.y0 > plinth + 1 && acs < 3 && r.chance(0.12f)) {
                airCon(mb, {wi.h.x1 + 0.45f, wi.h.y0 + 0.2f, 0});
                acs++;
            } else if (wi.s.type == 0 && dishes < 2 && wi.h.y0 > plinth + 2 && r.chance(0.07f)) {
                satDish(mb, {wi.h.x0 - 0.35f, wi.h.y1 - 0.2f, 0}, r.range(-0.4f, 0.4f), 0.28f);
                dishes++;
            }
        }
        // drainpipes
        drainpipeAt(mb, front ? -w / 2 + 0.35f : w / 2 - 0.35f, top + 0.4f, 0.12f);
        mb.pop();
    }

    // ------------------------------------------------- end walls (+X, -X): blank panels
    for (int s = 0; s < 2; s++) {
        mb.push();
        mb.translate(s ? w / 2 : -w / 2, 0, 0);
        mb.rotateY(s ? kPi / 2 : -kPi / 2);
        mb.mat(wallMat);
        wallWithHoles(mb, -d / 2, d / 2, plinth, top, {}, wallC);
        std::vector<float> sx = {-d / 6, d / 6}, sy;
        for (int f = 1; f < floors; f++) sy.push_back(plinth + f * fh);
        seams(mb, -d / 2, d / 2, plinth, top, sx, sy, seamCol);
        mb.push(); mb.translate(0, 0, 0.07f);
        wallWithHoles(mb, -d / 2 - 0.07f, d / 2 + 0.07f, 0, plinth, {}, hex(0x8a857c));
        mb.boxFaces({0, plinth + 0.02f, 0.03f}, {d + 0.16f, 0.05f, 0.1f}, 16 | 4 | 8, hex(0x9a9690));
        mb.pop();
        // painted house number on the end wall
        if (s == 1) {
            mb.mat(tex::signMaterial(std::to_string(1 + seed % 47), Color{40, 70, 120, 255}, Color{240, 240, 240, 255}, 128, 96, false));
            mb.boxLabel({0, top - 1.6f, 0.02f}, {0.9f, 0.68f, 0.02f}, WHITE);
        }
        mb.pop();
    }

    // ------------------------------------------------- roof: slab, parapet, flashing, kit
    mb.mat(Mat::Roof);
    mb.plane(0, top + 0.05f, 0, w - 0.3f, d - 0.3f, WHITE);
    mb.mat(Mat::Concrete);
    Color parC = shade(wall, 0.92f);
    const float pH = 0.6f, pT = 0.25f;
    mb.box({0, top + pH / 2, d / 2 - pT / 2}, {w, pH, pT}, parC);
    mb.box({0, top + pH / 2, -d / 2 + pT / 2}, {w, pH, pT}, parC);
    mb.box({w / 2 - pT / 2, top + pH / 2, 0}, {pT, pH, d - 2 * pT}, parC);
    mb.box({-w / 2 + pT / 2, top + pH / 2, 0}, {pT, pH, d - 2 * pT}, parC);
    mb.mat(Mat::PaintedMetal);
    Color fl = hex(0x7a7e80);
    mb.bevelBox({0, top + pH + 0.02f, d / 2 - pT / 2}, {w + 0.1f, 0.04f, pT + 0.1f}, 0.01f, fl);
    mb.bevelBox({0, top + pH + 0.02f, -d / 2 + pT / 2}, {w + 0.1f, 0.04f, pT + 0.1f}, 0.01f, fl);
    mb.bevelBox({w / 2 - pT / 2, top + pH + 0.02f, 0}, {pT + 0.1f, 0.04f, d - 2 * pT}, 0.01f, fl);
    mb.bevelBox({-w / 2 + pT / 2, top + pH + 0.02f, 0}, {pT + 0.1f, 0.04f, d - 2 * pT}, 0.01f, fl);
    // roof kit
    ventShaft(mb, {-w * 0.3f, top, 1.2f}, 0.7f, 0.9f, 0.9f);
    ventShaft(mb, {w * 0.28f, top, -1.0f}, 0.7f, 0.9f, 0.9f);
    if (tall) {   // lift machine room
        mb.mat(Mat::Concrete);
        mb.bevelBox({0, top + 1.4f, 0.5f}, {3.2f, 2.8f, 3.4f}, 0.04f, shade(wall, 0.9f));
        mb.mat(Mat::Roof);
        mb.box({0, top + 2.85f, 0.5f}, {3.4f, 0.1f, 3.6f}, WHITE);
        mb.mat(Mat::PaintedMetal);
        mb.box({1.61f, top + 1.0f, 0.5f}, {0.05f, 1.9f, 0.9f}, hex(0x4a4e50));
    } else {   // roof hatch
        mb.mat(Mat::Concrete);
        mb.bevelBox({0, top + 0.45f, 0.8f}, {1.2f, 0.8f, 1.2f}, 0.03f, shade(wall, 0.9f));
        mb.mat(Mat::RustMetal);
        mb.box({0, top + 0.87f, 0.8f}, {1.0f, 0.05f, 1.0f}, hex(0x6a5a4a));
    }
    tvAntenna(mb, {w * 0.1f, top + 0.05f, -2.2f}, 2.6f, 0.3f);
    tvAntenna(mb, {-w * 0.15f, top + 0.05f, -1.4f}, 2.2f, 1.2f);

    // ------------------------------------------------- entrance: steps, canopy, door, lamp
    if (entrance) {
        float z = d / 2;
        mb.mat(Mat::Concrete);
        mb.bevelBox({0, 0.08f, z + 1.0f}, {3.2f, 0.16f, 2.0f}, 0.02f, hex(0x9a968e));
        mb.bevelBox({0, 0.23f, z + 0.6f}, {2.4f, 0.15f, 1.2f}, 0.02f, hex(0xa8a49c));
        // canopy slab on side walls
        mb.bevelBox({0, 2.95f, z + 0.95f}, {3.4f, 0.18f, 1.9f}, 0.03f, hex(0x8a8780));
        for (float s : {-1.0f, 1.0f}) {
            mb.bevelBox({s * 1.55f, 1.5f, z + 0.65f}, {0.22f, 2.75f, 1.3f}, 0.025f, shade(wall, 0.95f));
        }
        mb.mat(Mat::Roof);
        mb.box({0, 3.05f, z + 0.95f}, {3.3f, 0.02f, 1.8f}, WHITE);
        mb.worldUV(false);
        // door frame + metal door (two leaves, the right one opens)
        mb.mat(Mat::PaintedMetal);
        mb.boxFaces({0, 2.5f, z - 0.05f}, {1.6f, 0.1f, 0.12f}, 16 | 8, hex(0x2e2e2e));
        for (float s : {-1.0f, 1.0f}) mb.boxFaces({s * 0.75f, 1.42f, z - 0.05f}, {0.1f, 2.25f, 0.12f}, 16 | 1 | 2, hex(0x2e2e2e));
        mb.bevelBox({0.18f, 1.4f, z - 0.1f}, {1.02f, 2.15f, 0.06f}, 0.012f, doorCol);
        mb.bevelBox({-0.52f, 1.4f, z - 0.1f}, {0.42f, 2.15f, 0.06f}, 0.012f, doorCol);
        for (float yy : {0.9f, 1.9f}) mb.boxFaces({0.18f, yy, z - 0.065f}, {0.9f, 0.025f, 0.01f}, 16 | 4 | 8, shade(doorCol, 0.8f));
        mb.mat(xmat(XMat::Chrome));
        mb.bevelBox({0.6f, 1.25f, z - 0.03f}, {0.04f, 0.3f, 0.05f}, 0.01f, hex(0xc8c8c8));
        mb.bevelBox({0.6f, 1.25f, z - 0.05f}, {0.08f, 0.04f, 0.06f}, 0.008f, hex(0xc8c8c8));
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({0.3f, 2.38f, z - 0.02f}, {0.36f, 0.06f, 0.06f}, 0.01f, hex(0x2a2a2a));   // door closer
        // intercom panel
        mb.mat(tex::signMaterial("☎ 1 2 3 · 4 5 6 · 7 8 9", Color{50, 52, 56, 255}, Color{200, 205, 210, 255}, 128, 160, false));
        mb.boxLabel({-1.1f, 1.45f, z + 0.03f}, {0.18f, 0.24f, 0.04f}, WHITE);
        // lamp above the door (glows at night)
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({0, 2.72f, z + 0.06f}, {0.3f, 0.12f, 0.12f}, 0.02f, hex(0x3a3a3a));
        mb.mat(xmat(XMat::GlassLit));
        mb.push(); mb.translate(0, 2.64f, z + 0.1f); mb.scale(1, 0.7f, 1);
        mb.sphereCap({0, 0, 0}, 0.1f, hex(0xffe0a0), kPi / 2, kPi / 2, 3, 10);
        mb.pop();
        // entrance number plate
        mb.mat(tex::signMaterial("1", Color{30, 60, 120, 255}, Color{255, 255, 255, 255}, 64, 64, false));
        mb.boxLabel({1.1f, 2.3f, z + 0.03f}, {0.25f, 0.25f, 0.02f}, WHITE);
        mb.worldUV(true);
    }
    mb.worldUV(wu);
    mb.pop();
}

// =====================================================================================
// Shop pavilion
// =====================================================================================

void shopBuilding(MeshBuilder& mb, const std::string& name, Color body, Color awning, unsigned seed) {
    const float W = 14, H = 6, D = 8;
    Rng r(seed);
    float fz = D / 2;
    bool wu = mb.worldUV(true);
    // body walls: front with openings, other sides plain
    std::vector<Hole> holes = {{-6.2f, -2.2f, 0.9f, 3.25f}, {2.2f, 6.2f, 0.9f, 3.25f}, {-1.2f, 1.2f, 0.15f, 3.0f}};
    mb.mat(Mat::Plaster);
    mb.push(); mb.translate(0, 0, fz);
    wallWithHoles(mb, -W / 2, W / 2, 0.9f, H, holes, body);
    mb.pop();
    mb.box({0, H / 2 + 0.45f, -0.01f}, {W, H - 0.9f, D - 0.02f}, body);   // sides/back (front face hidden behind the wall)
    // tiled plinth band
    mb.mat(Mat::WallTiles);
    for (auto [x0, x1] : {std::pair{-W / 2 - 0.05f, -1.2f}, {1.2f, W / 2 + 0.05f}})
        mb.box({(x0 + x1) / 2, 0.45f, fz + 0.03f}, {x1 - x0, 0.9f, 0.1f}, hex(0x8a8070));
    mb.mat(Mat::Concrete);
    mb.box({0, 0.45f, 0}, {W + 0.1f, 0.9f, D - 0.1f}, hex(0x77736a));
    // cornice + roof
    mb.bevelBox({0, H + 0.2f, 0}, {W + 0.6f, 0.4f, D + 0.6f}, 0.05f, hex(0x3a3834));
    mb.mat(Mat::Roof);
    mb.plane(0, H + 0.41f, 0, W + 0.4f, D + 0.4f, WHITE);
    mb.worldUV(false);

    Color fr = hex(0xc8ccd0);   // anodised aluminium
    // shop windows: interior display box, goods, frames, glass
    for (float s : {-4.2f, 4.2f}) {
        Hole h = {s - 2.0f, s + 2.0f, 0.9f, 3.25f};
        // shallow display interior
        mb.mat(Mat::Plaster);
        mb.quad({h.x0, h.y0, fz - 1.2f}, {h.x1, h.y0, fz - 1.2f}, {h.x1, h.y1, fz - 1.2f}, {h.x0, h.y1, fz - 1.2f}, shade(body, 1.25f));
        mb.mat(Mat::Wood);
        mb.quad({h.x0, h.y0, fz}, {h.x1, h.y0, fz}, {h.x1, h.y0, fz - 1.2f}, {h.x0, h.y0, fz - 1.2f}, hex(0x8a6a4a));
        mb.mat(Mat::Plaster);
        reveals(mb, {h.x0, h.x1, h.y0 - 0.001f, h.y1}, -1.2f, shade(body, 0.9f), false);
        // shelves with goods
        mb.mat(Mat::Wood);
        for (int row = 0; row < 3; row++) mb.bevelBox({s, 1.25f + row * 0.62f, fz - 0.95f}, {3.8f, 0.04f, 0.4f}, 0.01f, hex(0xb89a70));
        mb.mat(Mat::Plain);
        unsigned rr = seed * 31 + (s > 0 ? 7 : 3);
        for (int row = 0; row < 3; row++)
            for (int i = 0; i < 11; i++) {
                rr = rr * 1103515245u + 12345u;
                float hgt = 0.14f + ((rr >> 8) % 10) * 0.025f, wd = 0.16f + ((rr >> 12) % 5) * 0.03f;
                Color cc = hex(0x4a6a8a + ((rr >> 4) & 0x7f7f7f));
                float x = s - 1.75f + i * 0.33f, y = 1.27f + row * 0.62f;
                if ((rr >> 20) % 3 == 0) {
                    mb.cylinder({x, y + hgt / 2, fz - 0.95f}, 0.06f, 0.06f, hgt, cc, 8);
                    mb.cylinder({x, y + hgt + 0.03f, fz - 0.95f}, 0.025f, 0.05f, 0.06f, cc, 8);
                } else {
                    mb.bevelBox({x, y + hgt / 2, fz - 0.95f}, {wd, hgt, 0.18f}, 0.01f, cc);
                }
            }
        // frame with mullions + glass
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({s, h.y1 + 0.04f, fz + 0.02f}, {4.1f, 0.1f, 0.14f}, 0.015f, fr);
        mb.bevelBox({s, h.y0 - 0.02f, fz + 0.04f}, {4.1f, 0.08f, 0.2f}, 0.015f, fr);
        for (float q : {-2.0f, -0.67f, 0.67f, 2.0f}) mb.bevelBox({s + q, (h.y0 + h.y1) / 2, fz + 0.02f}, {0.08f, h.y1 - h.y0, 0.12f}, 0.01f, fr);
        mb.bevelBox({s, 2.6f, fz + 0.02f}, {4.0f, 0.06f, 0.1f}, 0.01f, fr);
        mb.mat(Mat::Glass);
        mb.quad({h.x0, h.y0, fz + 0.01f}, {h.x1, h.y0, fz + 0.01f}, {h.x1, h.y1, fz + 0.01f}, {h.x0, h.y1, fz + 0.01f}, hex(0xa8c8d8, 70));
        // roll-down shutter box above the window
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({s, 3.5f, fz + 0.14f}, {4.1f, 0.32f, 0.28f}, 0.03f, hex(0x9a9ea0));
        // "sale" sticker / opening hours on the glass
        if (s < 0) {
            mb.mat(tex::signMaterial("08:00 – 22:00", Color{250, 250, 245, 255}, Color{40, 40, 40, 255}, 192, 64, false));
            mb.boxLabel({s + 1.4f, 1.3f, fz + 0.03f}, {0.6f, 0.2f, 0.01f}, WHITE);
        }
    }
    // door: aluminium frame, glass leaf, push bar
    mb.mat(Mat::PaintedMetal);
    for (float q : {-1.2f, 1.2f}) mb.bevelBox({q, 1.55f, fz + 0.02f}, {0.14f, 3.1f, 0.2f}, 0.02f, fr);
    mb.bevelBox({0, 3.05f, fz + 0.02f}, {2.5f, 0.14f, 0.2f}, 0.02f, fr);
    mb.mat(Mat::Wood);
    mb.quad({-1.13f, 0.15f, fz - 0.2f}, {1.13f, 0.15f, fz - 0.2f}, {1.13f, 3.0f, fz - 0.2f}, {-1.13f, 3.0f, fz - 0.2f}, hex(0x3a3028));
    mb.mat(Mat::PaintedMetal);
    for (float q : {-0.56f, 0.56f}) {
        mb.bevelBox({q, 1.5f, fz - 0.02f}, {1.08f, 2.7f, 0.05f}, 0.012f, fr);
    }
    mb.mat(Mat::Glass);
    for (float q : {-0.56f, 0.56f}) mb.box({q, 1.65f, fz + 0.005f}, {0.9f, 2.2f, 0.02f}, hex(0xa8c8d8, 90));
    mb.mat(xmat(XMat::Chrome));
    for (float q : {-0.56f, 0.56f}) mb.pipe({{q - 0.35f, 1.1f, fz + 0.02f}, {q - 0.35f, 1.1f, fz + 0.1f}, {q + 0.35f, 1.1f, fz + 0.1f}, {q + 0.35f, 1.1f, fz + 0.02f}}, 0.018f, hex(0xd0d0d0), 6, false, 0.04f);
    mb.mat(tex::signMaterial("ОТКРЫТО", Color{34, 34, 34, 255}, Color{102, 255, 102, 255}, 256, 80, true));
    mb.boxLabel({-0.56f, 2.1f, fz + 0.03f}, {0.6f, 0.2f, 0.02f}, WHITE);
    mb.mat(Mat::Concrete);
    mb.bevelBox({0, 0.08f, fz + 0.6f}, {3.0f, 0.16f, 1.2f}, 0.02f, hex(0x9a968e));
    // sign box (back-lit)
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 4.75f, fz + 0.2f}, {9.6f, 1.7f, 0.4f}, 0.05f, hex(0x1a1814));
    mb.mat(tex::signMaterial(name, Color{28, 26, 22, 255}, Color{255, 204, 0, 255}, 704, 128, true));
    mb.boxLabel({0, 4.75f, fz + 0.41f}, {9.1f, 1.4f, 0.02f}, WHITE);
    // awning: sloped striped fabric + scalloped valance + arms
    mb.mat(Mat::Fabric);
    const int N = 10;
    float aw = W - 0.4f;
    for (int i = 0; i < N; i++) {
        float x0 = -aw / 2 + aw * i / N, x1 = -aw / 2 + aw * (i + 1) / N;
        Color c = (i % 2) ? hex(0xf2ecdf) : awning;
        // sloped surface from the wall (y 3.85) to the front edge (y 3.2, z +1.6), slight sag
        std::vector<std::vector<Vector3>> g;
        for (int k = 0; k <= 4; k++) {
            float t = k / 4.0f;
            float y = 3.85f - 0.65f * t - sinf(t * kPi) * 0.06f, z = fz + 0.05f + 1.6f * t;
            g.push_back({{x0, y, z}, {x1, y, z}});
        }
        std::reverse(g.begin(), g.end());
        mb.surface(g, c, false, 30);
        // valance flap with a scallop
        mb.quad({x0, 2.95f, fz + 1.66f}, {x1, 2.95f, fz + 1.66f}, {x1, 3.2f, fz + 1.66f}, {x0, 3.2f, fz + 1.66f}, c);
        mb.triangle({x0, 2.95f, fz + 1.66f}, {(x0 + x1) / 2, 2.85f, fz + 1.66f}, {x1, 2.95f, fz + 1.66f}, c);
        mb.quad({x1, 2.95f, fz + 1.645f}, {x0, 2.95f, fz + 1.645f}, {x0, 3.2f, fz + 1.645f}, {x1, 3.2f, fz + 1.645f}, shade(c, 0.8f));
    }
    mb.mat(Mat::PaintedMetal);
    for (float q : {-aw / 2, 0.0f, aw / 2}) detail::rod(mb, {q, 2.6f, fz + 0.05f}, {q, 3.2f, fz + 1.6f}, 0.035f, hex(0x5a5a5a));
    // planters with shrubs (collision rects at x ±2.3)
    for (float q : {-2.3f, 2.3f}) {
        mb.mat(Mat::Concrete);
        mb.push(); mb.translate(q, 0, fz + 0.55f);
        mb.lathe({{0.0f, 0.0f}, {0.24f, 0.0f}, {0.3f, 0.6f}, {0.26f, 0.62f}, {0.24f, 0.55f}, {0, 0.55f}}, hex(0x9a9690), 10, 40);
        mb.pop();
        mb.mat(Mat::Foliage);
        detail::blob(mb, {q, 0.95f, fz + 0.55f}, {0.4f, 0.38f, 0.4f}, hex(0x6f9a5a), seed + (q > 0 ? 3 : 9), 5, 8, 0.25f);
        detail::blob(mb, {q + 0.1f, 1.25f, fz + 0.5f}, {0.26f, 0.26f, 0.26f}, hex(0x7aa864), seed + (q > 0 ? 5 : 11), 4, 7, 0.25f);
    }
    // side AC + back door
    airCon(mb, {W / 2 + 0.01f, 4.0f, 0});
    mb.mat(Mat::Sidewalk);
    mb.worldUV(true);
    mb.box({0, 0.05f, fz + 1.7f}, {W + 0.6f, 0.1f, 3.4f}, WHITE);
    mb.worldUV(wu);
    (void)r;
}

// =====================================================================================
// Shelter entrance block + ventilation mushroom
// =====================================================================================

void shelterVent(MeshBuilder& mb, Color body) {
    mb.mat(Mat::Concrete);
    mb.bevelBox({0, 0.35f, 0}, {0.8f, 0.7f, 0.8f}, 0.04f, body);
    mb.mat(Mat::RustMetal);
    Color m = hex(0x5a5e54);
    mb.cylinder({0, 1.0f, 0}, 0.16f, 0.16f, 0.7f, m, 12, false);
    mb.lathe({{0.0f, 1.32f}, {0.42f, 1.3f}, {0.46f, 1.36f}, {0.3f, 1.5f}, {0.0f, 1.55f}}, m, 14, 40);
    for (int i = 0; i < 4; i++) {
        float a = i * kPi / 2 + 0.4f;
        detail::rod(mb, {cosf(a) * 0.15f, 1.2f, sinf(a) * 0.15f}, {cosf(a) * 0.38f, 1.31f, sinf(a) * 0.38f}, 0.03f, m);
    }
}

void shelterEntrance(MeshBuilder& mb, float w, float h, Color body) {
    const float D = 3.2f, fz = D / 2;
    bool wu = mb.worldUV(true);
    // body with the hatch opening on +Z (opening 2.8 x 1.6, bottom at 0)
    Hole op = {-1.4f, 1.4f, 0.0f, 1.6f};
    mb.mat(Mat::Concrete);
    mb.push(); mb.translate(0, 0, fz);
    wallWithHoles(mb, -w / 2, w / 2, 0, h, {op}, body);
    reveals(mb, op, -1.2f, shade(body, 0.5f), false);
    mb.mat(Mat::Plain);
    mb.quad({op.x0, op.y0, -1.2f}, {op.x1, op.y0, -1.2f}, {op.x1, op.y1, -1.2f}, {op.x0, op.y1, -1.2f}, hex(0x050505));
    mb.quad({op.x0, 0.01f, 0}, {op.x1, 0.01f, 0}, {op.x1, 0.01f, -1.2f}, {op.x0, 0.01f, -1.2f}, hex(0x0a0a0a));
    mb.pop();
    mb.mat(Mat::Concrete);
    mb.boxFaces({0, h / 2, -0.01f}, {w, h, D - 0.02f}, 1 | 2 | 32, body);
    mb.bevelBox({0, h + 0.1f, 0}, {w + 0.3f, 0.2f, D + 0.3f}, 0.04f, shade(body, 1.1f));
    // weathering band at the foot
    mb.boxFaces({0, 0.15f, 0}, {w + 0.04f, 0.3f, D + 0.04f}, 1 | 2 | 32, shade(body, 0.75f));
    mb.worldUV(false);
    // angle-iron hatch frame (rusty), hinges, a padlock hasp
    mb.mat(Mat::RustMetal);
    Color rc = hex(0x6b3a1e);
    mb.bevelBox({0, 1.66f, fz + 0.04f}, {3.0f, 0.12f, 0.1f}, 0.015f, rc);
    for (float s : {-1.0f, 1.0f}) mb.bevelBox({s * 1.46f, 0.8f, fz + 0.04f}, {0.12f, 1.72f, 0.1f}, 0.015f, rc);
    mb.bevelBox({0, 0.06f, fz + 0.04f}, {3.0f, 0.12f, 0.1f}, 0.015f, rc);
    for (float y : {0.3f, 1.3f}) mb.cylinder({-1.52f, y, fz + 0.1f}, 0.035f, 0.035f, 0.16f, hex(0x5a3018), 8);
    // the open hatch leaf leaning on the wall to the right
    mb.push(); mb.translate(std::min(w / 2 - 0.2f, 2.35f), 0.82f, fz + 0.1f); mb.rotateY(-1.45f);
    mb.bevelBox({0, 0, 0}, {1.3f, 1.62f, 0.06f}, 0.01f, hex(0x5a4a3a));
    for (float y : {-0.5f, 0.0f, 0.5f}) mb.bevelBox({0, y, 0.04f}, {1.2f, 0.06f, 0.04f}, 0.01f, hex(0x4a3a2a));
    mb.pop();
    // civil defence sign + stencil warning
    mb.mat(tex::signMaterial("ГО", Color{232, 116, 26, 255}, Color{29, 79, 156, 255}, 128, 128, false));
    mb.boxLabel({w / 2 - 0.6f, h - 0.6f, fz + 0.02f}, {0.6f, 0.6f, 0.03f}, WHITE);
    mb.mat(tex::signMaterial("УБЕЖИЩЕ №" + std::to_string(3 + ((int)(w * 10) % 40)), Color{210, 205, 190, 255}, Color{150, 30, 20, 255}, 256, 64, false));
    mb.boxLabel({-w / 2 + 0.95f, h - 0.45f, fz + 0.02f}, {1.4f, 0.35f, 0.02f}, WHITE);
    // ventilation mushroom on the roof
    mb.push(); mb.translate(-w / 2 + 0.8f, h + 0.2f, -0.6f);
    shelterVent(mb, shade(body, 1.05f));
    mb.pop();
    mb.worldUV(wu);
}

// =====================================================================================
// Garage with corrugated swing doors
// =====================================================================================

void garage(MeshBuilder& mb, Color body, Color door) {
    const float W = 5.5f, H = 3.0f, D = 4.0f, fz = D / 2;
    bool wu = mb.worldUV(true);
    Hole op = {-2.1f, 2.1f, 0, 2.45f};
    mb.mat(Mat::Brick);
    mb.push(); mb.translate(0, 0, fz);
    wallWithHoles(mb, -W / 2, W / 2, 0, H, {op}, body);
    mb.pop();
    mb.boxFaces({0, H / 2, -0.01f}, {W, H, D - 0.02f}, 1 | 2 | 32, body);
    // concrete lintel + roof slab with overhang, bitumen on top, drip edge
    mb.mat(Mat::Concrete);
    mb.bevelBox({0, 2.6f, fz + 0.02f}, {4.7f, 0.3f, 0.1f}, 0.02f, hex(0x9a968c));
    mb.bevelBox({0, H + 0.08f, 0.15f}, {W + 0.2f, 0.16f, D + 0.5f}, 0.03f, hex(0x8a867e));
    mb.mat(Mat::Roof);
    mb.plane(0, H + 0.165f, 0.15f, W + 0.15f, D + 0.45f, WHITE);
    mb.worldUV(false);
    // corrugated doors (two leaves), trapezoid profile
    mb.mat(Mat::RustMetal);
    for (int leaf = 0; leaf < 2; leaf++) {
        float x0 = leaf ? 0.01f : -2.05f, x1 = leaf ? 2.05f : -0.01f;
        std::vector<Vector3> bot, topR;
        const float P = 0.12f;
        int n = (int)((x1 - x0) / P);
        for (int i = 0; i <= n; i++) {
            float xa = x0 + (x1 - x0) * i / n;
            for (int k = 0; k < 2 && !(i == n && k == 1); k++) {
                float x = xa + (k ? P * 0.5f : 0);
                float z = fz - 0.02f + ((k == 0) ? 0.025f : 0.0f);
                bot.push_back({x, 0.05f, z});
                topR.push_back({x, 2.42f, z});
            }
        }
        mb.surface({topR, bot}, door, false, 25);
        // frame (angle iron) around the leaf
        Color fc = shade(door, 0.8f);
        mb.bevelBox({(x0 + x1) / 2, 2.4f, fz + 0.03f}, {x1 - x0, 0.06f, 0.04f}, 0.01f, fc);
        mb.bevelBox({(x0 + x1) / 2, 0.08f, fz + 0.03f}, {x1 - x0, 0.06f, 0.04f}, 0.01f, fc);
        mb.bevelBox({(x0 + x1) / 2, 1.25f, fz + 0.03f}, {x1 - x0, 0.05f, 0.04f}, 0.01f, fc);
        for (float x : {x0 + 0.03f, x1 - 0.03f}) mb.bevelBox({x, 1.24f, fz + 0.03f}, {0.06f, 2.38f, 0.04f}, 0.01f, fc);
        // hinges
        float hx = leaf ? x1 + 0.02f : x0 - 0.02f;
        for (float y : {0.4f, 2.0f}) mb.cylinder({hx, y, fz + 0.04f}, 0.03f, 0.03f, 0.18f, hex(0x3a3a3a), 8);
    }
    // hasp + padlock, number
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 1.3f, fz + 0.07f}, {0.3f, 0.06f, 0.03f}, 0.008f, hex(0x4a4a4a));
    mb.bevelBox({0.05f, 1.2f, fz + 0.09f}, {0.08f, 0.1f, 0.04f}, 0.01f, hex(0x8a7a3a));
    mb.torus({0.05f, 1.27f, fz + 0.09f}, 0.03f, 0.007f, hex(0x9a9a9a), 4, 8, kPi);
    unsigned num = (unsigned)(door.r * 7 + door.g * 3 + body.b) % 90 + 10;
    mb.mat(tex::signMaterial(std::to_string(num), Color{235, 235, 230, 255}, Color{30, 30, 30, 255}, 64, 48, false, false));
    mb.boxLabel({1.3f, 2.12f, fz + 0.06f}, {0.3f, 0.22f, 0.01f}, WHITE);
    mb.worldUV(wu);
}

// =====================================================================================
// Hospital (two-storey, plastered, entrance porch with columns)
// =====================================================================================

void hospitalBuilding(MeshBuilder& mb) {
    const float W = 14, H = 6, D = 8, fz = D / 2;
    Color wall = hex(0xe6e6e2);
    Rng r(4242);
    bool wu = mb.worldUV(true);
    std::vector<Hole> holes;
    std::vector<std::pair<Hole, WinStyle>> wins;
    for (int fl = 0; fl < 2; fl++)
        for (float x : {-5.6f, -3.4f, 3.4f, 5.6f, -1.2f, 1.2f}) {
            if (fl == 0 && fabsf(x) < 2) continue;
            Hole h = {x - 0.65f, x + 0.65f, 0.95f + fl * 2.9f, 2.3f + fl * 2.9f};
            WinStyle s; s.frame = hex(0xf0f0f0); s.lit = r.chance(0.5f); s.glass = s.lit ? hex(0xe8f0ff) : hex(0x2c3840);
            holes.push_back(h);
            wins.push_back({h, s});
        }
    Hole door = {-0.75f, 0.75f, 0.3f, 2.5f};
    holes.push_back(door);
    mb.mat(Mat::Plaster);
    mb.push(); mb.translate(0, 0, fz);
    wallWithHoles(mb, -W / 2, W / 2, 0.6f, H, holes, wall);
    for (auto& [h, s] : wins) windowUnit(mb, h, (gfx::MatId)Mat::Plaster, wall, s);
    mb.mat(Mat::Plaster);
    reveals(mb, door, -0.2f, shade(wall, 0.85f), false);
    mb.pop();
    mb.boxFaces({0, H / 2, -0.01f}, {W, H, D - 0.02f}, 1 | 2 | 32, wall);
    mb.mat(Mat::Concrete);
    mb.boxFaces({0, 0.3f, 0}, {W + 0.12f, 0.6f, D + 0.12f}, 63, hex(0x9a9a96));
    mb.bevelBox({0, H + 0.2f, 0}, {W + 0.4f, 0.4f, D + 0.4f}, 0.06f, hex(0x9a9a9a));
    mb.mat(Mat::Roof);
    mb.plane(0, H + 0.41f, 0, W + 0.3f, D + 0.3f, WHITE);
    // porch: steps, columns, roof slab
    mb.mat(Mat::Concrete);
    mb.bevelBox({0, 0.1f, fz + 1.1f}, {3.6f, 0.2f, 2.2f}, 0.02f, hex(0xb0aca4));
    mb.bevelBox({0, 0.25f, fz + 0.7f}, {2.8f, 0.1f, 1.4f}, 0.02f, hex(0xb8b4ac));
    mb.bevelBox({0, 3.0f, fz + 1.1f}, {3.8f, 0.2f, 2.3f}, 0.04f, hex(0xd8d8d4));
    mb.worldUV(false);
    for (float s : {-1.6f, 1.6f}) mb.cylinder({s, 1.5f, fz + 2.0f}, 0.12f, 0.12f, 2.8f, hex(0xe8e8e4), 12);
    // door
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 1.4f, fz - 0.17f}, {1.45f, 2.2f, 0.06f}, 0.012f, hex(0x9a2a2a));
    mb.mat(Mat::Glass);
    mb.box({0, 1.85f, fz - 0.13f}, {1.0f, 0.8f, 0.02f}, hex(0xa8c8d8, 100));
    // red cross + sign
    mb.mat(Mat::Plain);
    mb.bevelBox({0, 4.75f, fz + 0.05f}, {1.6f, 0.45f, 0.1f}, 0.02f, hex(0xcc2222));
    mb.bevelBox({0, 4.75f, fz + 0.05f}, {0.45f, 1.6f, 0.1f}, 0.02f, hex(0xcc2222));
    mb.mat(tex::signMaterial("БОЛЬНИЦА", Color{238, 238, 238, 255}, Color{204, 34, 34, 255}, 256, 64, false));
    mb.boxLabel({0, 3.4f, fz + 2.21f}, {3.2f, 0.6f, 0.06f}, WHITE);
    mb.worldUV(wu);
}

}  // namespace models
