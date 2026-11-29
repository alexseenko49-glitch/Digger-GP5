// Building surfaces: grain, red & silicate brick, concrete, plaster, panel facade, roof,
// shelter wall (oil paint + whitewash), shelter floor (dirty screed with puddles).
#include "tex/texgen.h"
#include "tex/pbr.h"
#include <algorithm>
#include <cmath>

namespace tex {

// ---------------------------------------------------------------------------- grain
// The original's universal "GR" detail map: light, neutral, used on tinted props.
void genGrain(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field stain = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 48, seed + 2, 3);
        float mid = nG(u, v, 12, seed + 3, 3);
        Voronoi pores = nV(u, v, 90, seed + 4);
        float pit = smooth01(0.16f, 0.05f, pores.f1) * (hash2((int)(pores.id & 1023), 7, seed) < 0.35f ? 1.0f : 0.0f);
        float st = stain.at(u, v);
        float k = 0.86f + (fine - 0.5f) * 0.12f + (mid - 0.5f) * 0.10f - smooth01(0.55f, 0.85f, st) * 0.14f - pit * 0.25f;
        s.setAlbedo(i, k, k * 0.995f, k * 0.985f);
        s.h[i] = 0.55f + (fine - 0.5f) * 0.25f + (mid - 0.5f) * 0.2f - pit * 0.35f;
        s.rough[i] = 0.86f + (fine - 0.5f) * 0.1f;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 5; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.15f, 0.4f)), 0.5f * n / 512.0f);
    applyCracks(s, cr, 0.25f, 0.45f);
}

// ---------------------------------------------------------------------------- brick
// Shared brick-bond layout (metres). Multi-row bond: 3 stretcher courses then 1 header course.
struct BrickCell {
    int row, col, header;
    float lx, ly, bw, bh;   // local position inside the cell (incl. half mortar), cell size
    uint32_t id;
};
static BrickCell brickAt(float u, float v, int rows, int stretchers, float tileM) {
    BrickCell c;
    float y = v * rows;
    c.row = (int)floorf(y);
    float fy = y - c.row;
    c.header = (c.row % 4 == 3) ? 1 : 0;
    int per = c.header ? stretchers * 2 : stretchers;
    float off = c.header ? 0.25f : ((c.row / 1) % 2) * 0.5f;
    float x = u * per + off;
    c.col = (int)floorf(x);
    float fx = x - c.col;
    c.col = wrapi(c.col, per);
    c.bw = tileM / per;
    c.bh = tileM / rows;
    c.lx = fx * c.bw;
    c.ly = fy * c.bh;
    c.id = hashu(c.col, c.row, 977u + c.header);
    return c;
}

static void genBrickCommon(Surface& s, uint32_t seed, bool silicate) {
    Rng r(seed);
    const int n = s.n;
    const float T = 2.0f;                    // tile size in metres (uvScale 0.5)
    const int rows = silicate ? 22 : 26;      // course height 77 mm (red) / 91 mm (silicate, 88 mm brick)
    const int str = 8;                        // 250 mm stretchers
    const float mortar = 0.0105f;
    Field grime = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 11, 4); });
    Field efflo = lowField(n / 4, [&](float u, float v) { return nG(u, v, 4, seed + 12, 4); });
    s.each([&](int, int, int i, float u, float v) {
        BrickCell c = brickAt(u, v, rows, str, T);
        float hb = mortar * 0.5f;
        // chipped / rounded edges: perturb the edge distance with noise
        float chipN = nG(u, v, 64, seed + 3, 3);
        float chip = smooth01(0.55f, 0.85f, chipN) * 0.010f;
        float dx = std::min(c.lx, c.bw - c.lx), dy = std::min(c.ly, c.bh - c.ly);
        float d = std::min(dx, dy) - hb - chip;              // >0 inside the brick face
        float corner = std::max(0.0f, 0.012f - sqrtf(std::max(0.f, 0.012f - dx) * std::max(0.f, 0.012f - dx) + std::max(0.f, 0.012f - dy) * std::max(0.f, 0.012f - dy)));
        (void)corner;
        float face = smooth01(-0.0015f, 0.0035f, d);         // 0 = mortar, 1 = brick face
        float bv = hash2((int)(c.id & 0xffff), 3, seed) ;    // per-brick random
        float bv2 = hash2((int)(c.id >> 16), 5, seed);
        float fine = nG(u, v, 96, seed + 4, 3);
        float mott = nG(u, v, 24, seed + 5, 3);
        C3 bc;
        if (!silicate) {
            C3 a = hexc(0x9a4630), b = hexc(0x7d3524), o = hexc(0xb0643f), dk = hexc(0x55291d);
            bc = mix3(a, b, bv);
            if (bv2 < 0.12f) bc = mix3(bc, dk, 0.7f);          // over-burnt bricks
            else if (bv2 > 0.88f) bc = mix3(bc, o, 0.6f);      // pale under-fired
            bc = mul3(bc, 0.9f + (mott - 0.5f) * 0.35f + (fine - 0.5f) * 0.2f);
        } else {
            C3 a = hexc(0xd8d3c6), b = hexc(0xc4beaf), y = hexc(0xd9cfae);
            bc = mix3(a, b, bv);
            if (bv2 > 0.8f) bc = mix3(bc, y, 0.5f);
            bc = mul3(bc, 0.95f + (mott - 0.5f) * 0.12f + (fine - 0.5f) * 0.12f);
        }
        // pores / lime inclusions
        Voronoi pv = nV(u, v, silicate ? 220 : 160, seed + 6);
        float pore = smooth01(0.22f, 0.06f, pv.f1) * ((pv.id & 7) == 0 ? 1.0f : 0.0f);
        bc = mul3(bc, 1.0f - pore * 0.45f);
        // mortar: grey-beige sandy, recessed, slightly concave
        C3 mc = silicate ? hexc(0xb5b0a4) : hexc(0xa29d92);
        mc = mul3(mc, 0.9f + (fine - 0.5f) * 0.35f);
        C3 col = mix3(mc, bc, face);
        float hFace = 0.72f + (mott - 0.5f) * 0.06f + (fine - 0.5f) * 0.04f - pore * 0.2f + (bv - 0.5f) * 0.04f;
        float hMort = 0.36f + (fine - 0.5f) * 0.1f;
        float edgeRound = smooth01(0.0f, 0.006f, d);
        float hgt = lerpf(hMort, hFace * (0.85f + 0.15f * edgeRound), face);
        // weathering: soot/grime and efflorescence (salt bloom)
        float gm = grime.at(u, v);
        float soot = smooth01(0.5f, 0.85f, gm) * (silicate ? 0.25f : 0.3f);
        col = mul3(col, 1.0f - soot);
        float ef = smooth01(0.62f, 0.85f, efflo.at(u, v)) * (0.4f + 0.6f * (1 - face));
        if (!silicate) col = mix3(col, hexc(0xd8d2c4), ef * 0.55f);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = lerpf(0.95f, silicate ? 0.82f : 0.86f, face) - ef * 0.0f;
        s.ao[i] = lerpf(0.75f, 1.0f, face);
    });
    // a few cracked bricks and vertical grime streaks from the joints above
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 4; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, 1.4f + r.range(-0.4f, 0.4f), (int)(n * r.range(0.05f, 0.15f)), 0.6f * n / 512.0f, 1.2f, 0.45f);
    applyCracks(s, cr, 0.3f, 0.5f);
    streaks(s, r, silicate ? 40 : 25, 0.35f, silicate ? 0.22f : 0.15f, hexc(0x3b3631), 0.0f);
}
void genBrick(Surface& s, uint32_t seed) { genBrickCommon(s, seed, false); }
void genSilicateBrick(Surface& s, uint32_t seed) { genBrickCommon(s, seed, true); }

// ---------------------------------------------------------------------------- concrete
// Cast panel / slab concrete: neutral (tinted by vertex colour). 3 m tile.
void genConcrete(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field stain = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 2, seed + 21, 3);
        return nG(u + (w - 0.5f) * 0.3f, v, 3, seed + 22, 5);
    });
    Field wear = lowField(n / 4, [&](float u, float v) { return nG(u, v, 4, seed + 23, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 64, seed + 1, 3);
        float mid = nG(u, v, 16, seed + 2, 3);
        // formwork board imprint: horizontal boards 15 cm (20 per 3 m) with slight offsets
        float bv = v * 20;
        int board = (int)floorf(bv);
        float fb = bv - board;
        float boardTone = (hash2(board, 1, seed) - 0.5f) * 0.05f;
        float boardLine = smooth01(0.035f, 0.0f, std::min(fb, 1 - fb)) * 0.6f;
        // bug holes (air pores)
        Voronoi pv = nV(u, v, 120, seed + 3);
        bool isPore = (pv.id & 7) == 0;
        float prad = 0.12f + ((pv.id >> 8) & 255) / 255.0f * 0.2f;
        float pore = isPore ? smooth01(prad, prad * 0.4f, pv.f1) : 0.0f;
        // exposed aggregate in worn areas
        float wr = smooth01(0.6f, 0.8f, wear.at(u, v));
        Voronoi ag = nV(u, v, 200, seed + 4);
        float agg = wr * smooth01(0.35f, 0.2f, ag.f1);
        float st = stain.at(u, v);
        float k = 0.80f + (fine - 0.5f) * 0.10f + (mid - 0.5f) * 0.12f + boardTone - boardLine * 0.05f;
        k -= smooth01(0.5f, 0.85f, st) * 0.16f;
        k -= pore * 0.35f;
        k = lerpf(k, 0.62f + (hash2((int)(ag.id & 0xffff), 9, seed) - 0.5f) * 0.3f, agg * 0.7f);
        s.setAlbedo(i, k * 1.0f, k * 0.99f, k * 0.965f);
        s.h[i] = 0.6f + (fine - 0.5f) * 0.22f + (mid - 0.5f) * 0.15f - boardLine * 0.12f - pore * 0.5f + agg * 0.1f;
        s.rough[i] = 0.9f + (fine - 0.5f) * 0.08f - smooth01(0.6f, 0.9f, st) * 0.08f;
    });
    // panel joint (one horizontal seam per tile) and rust drips from embedded rebar
    s.each([&](int, int y, int i, float, float) {
        float d = fabsf((float)y - n * 0.5f) / (n / 512.0f);
        float m = smooth01(3.5f, 1.0f, d);
        if (m > 0) { s.mulAlbedo(i, 1 - 0.35f * m); s.h[i] -= 0.35f * m; s.ao[i] *= 1 - 0.4f * m; }
    });
    streaks(s, r, 6, 0.3f, 0.5f, hexc(0x7a4a28), 0.0f, 0.5f, 0.52f);
    streaks(s, r, 30, 0.5f, 0.18f, hexc(0x4a4842), -0.05f);
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 7; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.1f, 0.35f)), 0.55f * n / 512.0f, 1.3f, 0.4f, 2);
    applyCracks(s, cr, 0.3f, 0.5f);
}

// ---------------------------------------------------------------------------- plaster
// Interior lime plaster (tinted by vertex colour): fine stucco, trowel marks, damp stains with
// tide lines, peeling patches with the grey render beneath, hairline cracks.
void genPlaster(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field damp = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 3, seed + 31, 3);
        float d = nG(u + (w - 0.5f) * 0.25f, v + (w - 0.5f) * 0.25f, 3, seed + 32, 5);
        return d + smooth01(0.7f, 1.0f, v) * 0.15f;        // more damp towards the floor
    });
    Field peel = lowField(n / 2, [&](float u, float v) {
        float w = nG(u, v, 6, seed + 33, 3);
        return nG(u + (w - 0.5f) * 0.1f, v + (w - 0.5f) * 0.1f, 5, seed + 34, 5);
    });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 128, seed + 1, 2);
        float stucco = nG(u, v, 40, seed + 2, 3);
        // trowel: anisotropic low-frequency swirl
        float trowel = nG(u * 0.5f + v * 0.25f, v, 6, seed + 3, 3);
        float k = 0.93f + (fine - 0.5f) * 0.05f + (stucco - 0.5f) * 0.05f + (trowel - 0.5f) * 0.03f;
        C3 col = {k, k * 0.99f, k * 0.97f};
        float hgt = 0.6f + (fine - 0.5f) * 0.12f + (stucco - 0.5f) * 0.18f + (trowel - 0.5f) * 0.15f;
        float rough = 0.9f;
        // damp stain: yellow-brown with a darker tide line at the edge
        float dm = damp.at(u, v);
        float stain = smooth01(0.76f, 0.86f, dm);
        float tide = smooth01(0.02f, 0.0f, fabsf(dm - 0.78f)) * 0.5f;
        col = mix3(col, mul3(hexc(0xd4c7a4), k), stain * 0.35f);
        col = mix3(col, hexc(0xa08a64), tide * 0.2f);
        // mould spots inside the wettest areas
        float mold = smooth01(0.86f, 0.95f, dm) * smooth01(0.5f, 0.7f, nG(u, v, 60, seed + 5, 3));
        col = mix3(col, hexc(0x3a3d30), mold * 0.6f);
        // peeling: top coat gone -> grey cement render; raised flaking rim
        float pm = peel.at(u, v);
        float hole = smooth01(0.90f, 0.905f, pm) * 0.8f;   // rare, small chipped spots only
        float rim = smooth01(0.01f, 0.0f, fabsf(pm - 0.902f)) * 0.3f;
        C3 render = mul3(hexc(0x9c968a), 0.9f + (fine - 0.5f) * 0.3f);
        col = mix3(col, render, hole);
        col = mul3(col, 1 - rim * 0.25f);
        hgt = lerpf(hgt, 0.3f + (fine - 0.5f) * 0.2f, hole) + rim * 0.15f;
        rough = lerpf(rough, 0.95f, hole);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 3; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.08f, 0.2f)), 0.2f * n / 512.0f, 1.0f, 0.4f, 1);
    applyCracks(s, cr, 0.1f, 0.12f, {0.7f, 0.68f, 0.65f});
}

// ---------------------------------------------------------------------------- panel facade
// 12 m tile = 4 bays x 4 floors of a 1970s panel block (3 m modules). alpha = lit-window mask.
void genPanelFacade(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    const float M = 12.0f;
    struct Win { bool lit; int curtain; float warm; float tone; int frameAge; };
    Win w[4][4];
    float panelTone[4][4];
    for (int fy = 0; fy < 4; fy++)
        for (int bx = 0; bx < 4; bx++) {
            w[fy][bx] = {r.chance(0.45f), r.irange(0, 4), r.f(), r.f(), r.irange(0, 2)};
            panelTone[fy][bx] = r.range(-0.04f, 0.04f);
        }
    Field dirt = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 41, 5); });
    s.each([&](int x, int y, int i, float u, float v) {
        float mx = u * M, my = v * M;               // metres; my grows downwards (top of tile = top)
        int bx = std::min(3, (int)(mx / 3)), fy = std::min(3, (int)(my / 3));
        float lx = mx - bx * 3, ly = my - fy * 3;    // inside module
        float fine = nG(u, v, 384, seed + 1, 2);
        float pebble = nG(u, v, 160, seed + 2, 2);
        float k = 0.86f + panelTone[fy][bx] + (fine - 0.5f) * 0.08f + (pebble - 0.5f) * 0.08f;
        C3 col = {k, k * 0.985f, k * 0.96f};
        float hgt = 0.6f + (pebble - 0.5f) * 0.2f + (fine - 0.5f) * 0.1f;
        float rough = 0.9f, metal = 0, alpha = 0, ao = 1;
        // panel seams with dark sealant (mastic), slightly recessed
        float sx = std::min(lx, 3 - lx), sy = std::min(ly, 3 - ly);
        float seam = smooth01(0.035f, 0.015f, std::min(sx, sy));
        float sealant = smooth01(0.06f, 0.02f, std::min(sx, sy));
        col = mix3(col, hexc(0x4a4540), seam * 0.85f);
        col = mix3(col, mul3(col, 0.82f), sealant * (1 - seam));
        hgt -= seam * 0.25f;
        ao *= 1 - seam * 0.4f;
        // window: 1.8 x 1.5 m, sill at 0.9 m above floor (module bottom = ly 3)
        const float wx0 = 0.6f, wx1 = 2.4f, wy0 = 0.6f, wy1 = 2.1f;
        const Win& W = w[fy][bx];
        float fr = 0.07f;   // frame width
        bool inOpen = lx > wx0 && lx < wx1 && ly > wy0 && ly < wy1;
        // reveal (shadowed jamb around the opening)
        float reveal = 0.12f;
        bool inReveal = lx > wx0 - reveal && lx < wx1 + reveal && ly > wy0 - reveal && ly < wy1 + 0.02f && !inOpen;
        if (inReveal) {
            col = mul3(col, 0.72f);
            hgt -= 0.15f;
            ao *= 0.7f;
        }
        if (inOpen) {
            float ox = lx - wx0, oy = ly - wy0, ww = wx1 - wx0, wh = wy1 - wy0;
            // frame layout: outer frame + vertical mullion at 2/3 + transom at 0.45 m from top (fortochka)
            bool frame = ox < fr || ox > ww - fr || oy < fr || oy > wh - fr || fabsf(ox - ww * 0.62f) < fr * 0.6f ||
                         (ox > ww * 0.62f && fabsf(oy - 0.45f) < fr * 0.5f);
            if (frame) {
                C3 fc = W.frameAge == 0 ? hexc(0xe6e2d8) : W.frameAge == 1 ? hexc(0xc9c2b0) : hexc(0x8b6a48);
                float peelN = nG(u, v, 200, seed + 5, 2);
                if (W.frameAge == 1 && peelN > 0.62f) fc = hexc(0x7a6650);
                col = fc;
                hgt = 0.75f;
                rough = 0.6f;
            } else {
                // glass: dark sky reflection gradient + curtains / tulle behind
                float gy = oy / wh;
                C3 g = mix3(hexc(0x8aa2b8), hexc(0x2e3c4a), gy * 0.8f + 0.1f);
                float refl = smooth01(0.4f, 0.0f, fabsf(ox / ww - gy * 0.6f - 0.15f)) * 0.25f;
                g = mix3(g, hexc(0xdfe6ee), refl);
                C3 inner = W.lit ? mix3(hexc(0xffd9a0), hexc(0xfff0d0), W.warm) : hexc(0x1c2026);
                float cur = 0;
                C3 cc = hexc(0xeae6dc);
                switch (W.curtain) {
                    case 0: cur = 0.0f; break;                                                         // bare
                    case 1: cur = 0.55f + 0.15f * sinf(ox * 60); cc = hexc(0xf2efe6); break;           // tulle
                    case 2: cur = (ox < ww * 0.3f || ox > ww * 0.78f) ? 0.9f : 0.35f; cc = hexc(0xc77b3a); break;  // orange curtains
                    case 3: cur = 0.8f * (0.6f + 0.4f * (fmodf(oy * 40, 1.0f) > 0.15f)); cc = hexc(0xd8d0b8); break; // blinds
                    default: cur = (ox < ww * 0.4f) ? 0.85f : 0.2f; cc = hexc(0x6f8a5a); break;       // green curtain
                }
                C3 behind = mix3(inner, W.lit ? mix3(cc, hexc(0xffe0b0), 0.4f) : mul3(cc, 0.35f), cur);
                col = mix3(behind, g, W.lit ? 0.25f : 0.6f);
                hgt = 0.55f;
                rough = 0.06f;
                alpha = W.lit ? 1.0f : 0.0f;
            }
        }
        // sill flashing (galvanised steel) under the window + dirt streaks from its ends
        if (lx > wx0 - 0.1f && lx < wx1 + 0.1f && ly >= wy1 && ly < wy1 + 0.06f) {
            col = mul3(hexc(0x9a9c98), 0.9f + (fine - 0.5f) * 0.3f);
            metal = 0.7f; rough = 0.45f; hgt = 0.85f;
        } else if (ly >= wy1 + 0.06f && !inOpen) {
            float below = ly - (wy1 + 0.06f);
            float streak = 0;
            for (float ex : {wx0 - 0.05f, wx1 + 0.05f, (wx0 + wx1) * 0.5f}) {
                float dx = fabsf(lx - ex - (nG(u, v, 40, seed + 7, 2) - 0.5f) * 0.1f);
                streak = std::max(streak, smooth01(0.1f, 0.0f, dx) * smooth01(0.4f + 0.8f * nG(u, 0.5f, 12, seed + 8, 2), 0.0f, below));
            }
            col = mul3(col, 1 - streak * 0.12f);
        }
        // weather grime, stronger under the roof edge & at seams
        float dm = dirt.at(u, v);
        col = mul3(col, 1 - smooth01(0.5f, 0.85f, dm) * 0.18f);
        (void)x; (void)y;
        s.setAlbedo(i, col.r, col.g, col.b);
        s.a[i] = alpha;
        s.h[i] = hgt;
        s.rough[i] = rough;
        s.metal[i] = metal;
        s.ao[i] = ao;
    });
    // rust drips from balcony anchors / drain pipe brackets (at floor lines)
    for (int f = 0; f < 4; f++) streaks(s, r, 3, 0.12f, 0.35f, hexc(0x7b4a2a), 0.0f, f * 0.25f + 0.0f, f * 0.25f + 0.01f);
    streaks(s, r, 30, 0.25f, 0.12f, hexc(0x55504a), 0.0f);
}

// ---------------------------------------------------------------------------- roof
// Bitumen roll roofing: 1 m overlapping strips, gravel dressing, blisters, patches, puddle marks.
void genRoof(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field patch = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 51, 4); });
    Field pud = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 52, 5); });
    s.each([&](int, int, int i, float u, float v) {
        float strip = u * 4;                 // 4 m tile -> 4 strips
        int si = (int)strip;
        float fs = strip - si;
        float overlap = smooth01(0.02f, 0.0f, fs) + smooth01(0.98f, 1.0f, fs);
        Voronoi gv = nV(u, v, 300, seed + 2, 1.0f);
        float grav = smooth01(0.45f, 0.2f, gv.f1);
        float gt = hash2((int)(gv.id & 0xfff), 1, seed);
        float fine = nG(u, v, 64, seed + 3, 3);
        C3 base = mul3(hexc(0x3c3a38), 0.9f + (fine - 0.5f) * 0.3f + (hash2(si, 2, seed) - 0.5f) * 0.12f);
        C3 g = mul3(mix3(hexc(0x6d6a66), hexc(0x8a847a), gt), 0.85f);
        C3 col = mix3(base, g, grav * 0.7f);
        float hgt = 0.5f + grav * 0.2f + (fine - 0.5f) * 0.15f + overlap * 0.25f;
        float rough = lerpf(0.75f, 0.92f, grav);
        // blisters
        Voronoi bl = nV(u, v, 14, seed + 4, 0.8f);
        float blister = ((bl.id & 7) == 0) ? smooth01(0.3f, 0.0f, bl.f1) : 0;
        hgt += blister * 0.3f;
        // fresh patches (black, smooth, glossy)
        float pm = smooth01(0.76f, 0.78f, patch.at(u, v));
        col = mix3(col, hexc(0x1e1d1c), pm * 0.85f);
        rough = lerpf(rough, 0.5f, pm);
        hgt += pm * 0.1f;
        // dried puddle stains: pale silt rings
        float pd = pud.at(u, v);
        float ring = smooth01(0.03f, 0.0f, fabsf(pd - 0.66f));
        float inside = smooth01(0.64f, 0.7f, pd);
        col = mix3(col, hexc(0x77736a), ring * 0.5f + inside * 0.15f);
        rough = lerpf(rough, 0.6f, inside * 0.5f);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 6; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.05f, 0.2f)), 0.6f * n / 512.0f);
    applyCracks(s, cr, 0.3f, 0.4f);
}

// ---------------------------------------------------------------------------- shelter wall
// 4 m tile, wall height 4 m (v = 0 at the top). Lower 1.6 m: glossy oil paint (green or
// blue-grey) with a dark dividing line; upper part: chalky whitewash. Peeling, bubbles, mould,
// rust-brown water streaks from the ceiling, damp at the floor.
void genShelterWallImpl(Surface& s, uint32_t seed, unsigned paintHex) {
    Rng r(seed);
    const int n = s.n;
    const float paintTop = 1.0f - 1.6f / 4.0f;   // v of the paint edge
    Field peel = lowField(n / 2, [&](float u, float v) {
        float w = nG(u, v, 4, seed + 61, 3);
        return nG(u + (w - 0.5f) * 0.12f, v + (w - 0.5f) * 0.12f, 6, seed + 62, 5);
    });
    Field mold = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 3, seed + 63, 3);
        return nG(u + w * 0.2f, v, 5, seed + 64, 5) + smooth01(0.75f, 1.0f, v) * 0.3f + smooth01(0.15f, 0.0f, v) * 0.15f;
    });
    Field damp = lowField(n / 4, [&](float u, float v) { return nG(u, v, 4, seed + 65, 4); });
    C3 paint = hexc(paintHex);
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 128, seed + 1, 2);
        float mid = nG(u, v, 24, seed + 2, 3);
        // concrete substrate (seen where coatings fell off)
        C3 conc = mul3(hexc(0x8e8a82), 0.9f + (mid - 0.5f) * 0.3f + (fine - 0.5f) * 0.2f);
        float edgeWob = (nG(u, v, 20, seed + 3, 2) - 0.5f) * 0.006f;
        bool painted = v > paintTop + edgeWob;
        float line = smooth01(0.004f, 0.0015f, fabsf(v - paintTop - edgeWob));
        float pm = peel.at(u, v);
        C3 col;
        float hgt, rough, ao = 1;
        if (painted) {
            // oil paint: glossy, brush streaks horizontal, bubbles
            float brush = nG(u * 0.25f, v * 4.0f, 32, seed + 4, 2);
            col = mul3(paint, 0.93f + (brush - 0.5f) * 0.08f + (mid - 0.5f) * 0.08f);
            hgt = 0.65f + (brush - 0.5f) * 0.05f;
            rough = 0.32f + (fine - 0.5f) * 0.08f + (1 - brush) * 0.08f;
            Voronoi bb = nV(u, v, 70, seed + 5);
            float bub = ((bb.id & 15) == 0) ? smooth01(0.35f, 0.0f, bb.f1) : 0;
            hgt += bub * 0.25f;
            // older paint layer (whitewash below) in chips; concrete in the worst spots
            float chip = smooth01(0.77f, 0.775f, pm);
            float deep = smooth01(0.85f, 0.86f, pm);
            float rim = smooth01(0.012f, 0.0f, fabsf(pm - 0.772f));
            col = mix3(col, hexc(0xc9c6b8), chip);
            col = mix3(col, conc, deep);
            col = mul3(col, 1 - rim * 0.35f);
            hgt = lerpf(hgt, 0.5f, chip) - deep * 0.1f + rim * 0.12f;
            rough = lerpf(rough, 0.92f, chip);
            // scuffs and scratches (horizontal-ish)
            float scr = nR(u * 2.0f, v * 0.3f, 24, seed + 6, 2);
            float sc = smooth01(0.93f, 0.99f, scr);
            col = mix3(col, hexc(0xa8a698), sc * 0.5f);
            rough = lerpf(rough, 0.7f, sc);
            // damp darkening near the floor
            float fl = smooth01(0.88f, 1.0f, v) * (0.5f + 0.5f * damp.at(u, v));
            col = mul3(col, 1 - fl * 0.3f);
        } else {
            // whitewash (lime): chalky, uneven brush coverage, concrete shows through
            float wash = nG(u, v, 12, seed + 7, 4);
            float brushW = nG(u * 0.25f, v, 64, seed + 9, 2);
            C3 ww = mul3(hexc(0xdedcd2), 0.96f + (fine - 0.5f) * 0.06f + (brushW - 0.5f) * 0.05f);
            float thin = smooth01(0.25f, 0.45f, wash);
            col = mix3(mix3(conc, ww, 0.6f), ww, thin);
            hgt = 0.55f + (fine - 0.5f) * 0.15f + (mid - 0.5f) * 0.15f;
            rough = 0.96f;
            float flake = smooth01(0.84f, 0.845f, pm);
            float rim = smooth01(0.012f, 0.0f, fabsf(pm - 0.842f));
            col = mix3(col, conc, flake);
            col = mul3(col, 1 - rim * 0.25f);
            hgt = lerpf(hgt, 0.4f, flake) + rim * 0.1f;
            // ceiling-edge soot / damp band
            float top = smooth01(0.08f, 0.0f, v) * (0.5f + 0.5f * damp.at(u, v));
            col = mul3(col, 1 - top * 0.35f);
        }
        // dividing stripe (thin dark line along the paint edge)
        col = mix3(col, mul3(paint, 0.45f), line * 0.9f);
        // mould: black-green colonies, densest at the bottom and in damp zones
        float md = mold.at(u, v);
        float mc = smooth01(0.78f, 1.0f, md) * smooth01(0.5f, 0.75f, nG(u, v, 90, seed + 8, 3));
        col = mix3(col, hexc(0x232a1e), mc * 0.85f);
        rough = lerpf(rough, 0.9f, mc);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
        s.ao[i] = ao * (1 - smooth01(0.95f, 1.0f, v) * 0.35f);
    });
    // water / rust streaks from the ceiling slab joints
    streaks(s, r, 22, 0.7f, 0.3f, hexc(0x6e5236), 0.1f, 0.0f, 0.05f);
    streaks(s, r, 14, 0.5f, 0.25f, hexc(0x4c4a40), 0.0f, 0.0f, 0.3f);
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 5; c++) crackLine(cr, n, r, r.f() * n, r.f() * n * 0.7f, 1.57f + r.range(-0.6f, 0.6f), (int)(n * r.range(0.1f, 0.3f)), 0.3f * n / 512.0f, 1.0f, 0.35f, 1);
    applyCracks(s, cr, 0.25f, 0.4f);
}
void genShelterWall(Surface& s, uint32_t seed) { genShelterWallImpl(s, seed, 0x4d6b55); }
void genShelterWallBlue(Surface& s, uint32_t seed) { genShelterWallImpl(s, seed, 0x4f6478); }

// ---------------------------------------------------------------------------- shelter floor
// Dirty cement screed with trowel swirls, cracks, dust, debris and puddles (low roughness).
void genShelterFloor(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field pud = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 2, seed + 71, 3);
        return nG(u + (w - 0.5f) * 0.3f, v + (w - 0.5f) * 0.3f, 3, seed + 72, 5);
    });
    Field dust = lowField(n / 4, [&](float u, float v) { return nG(u, v, 4, seed + 73, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 128, seed + 1, 2);
        float mid = nG(u, v, 20, seed + 2, 3);
        Voronoi sw = nV(u, v, 10, seed + 3);
        float swirl = 0.5f + 0.5f * sinf(sw.f1 * 40.0f + mid * 6);
        float k = 0.62f + (fine - 0.5f) * 0.1f + (mid - 0.5f) * 0.12f + (swirl - 0.5f) * 0.03f;
        C3 col = {k, k * 0.98f, k * 0.94f};
        float hgt = 0.5f + (fine - 0.5f) * 0.12f + (mid - 0.5f) * 0.2f + (swirl - 0.5f) * 0.04f;
        float rough = 0.88f;
        // dust and grit
        float ds = smooth01(0.45f, 0.75f, dust.at(u, v));
        col = mix3(col, hexc(0x8a8070), ds * 0.4f);
        Voronoi gr = nV(u, v, 260, seed + 4);
        float grit = ((gr.id & 7) == 0) ? smooth01(0.3f, 0.1f, gr.f1) : 0;
        col = mul3(col, 1 - grit * 0.3f);
        hgt += grit * 0.15f;
        // oil / rust stains
        float st = smooth01(0.7f, 0.8f, nG(u, v, 5, seed + 5, 4));
        col = mix3(col, hexc(0x3b3328), st * 0.5f);
        // puddles: fill the low areas to a flat level, dark & mirror-smooth, damp halo around
        float pm = pud.at(u, v) - (hgt - 0.5f) * 0.3f;
        float wet = smooth01(0.6f, 0.66f, pm);
        float water = smooth01(0.66f, 0.68f, pm);
        col = mul3(col, 1 - wet * 0.22f);
        col = mix3(col, mul3(col, 0.75f), water * 0.4f);
        rough = lerpf(rough, 0.45f, wet);
        rough = lerpf(rough, 0.03f, water);
        hgt = lerpf(hgt, 0.42f, water);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 9; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.1f, 0.4f)), 0.7f * n / 512.0f, 1.4f, 0.4f, 2);
    applyCracks(s, cr, 0.3f, 0.55f);
}

}  // namespace tex
