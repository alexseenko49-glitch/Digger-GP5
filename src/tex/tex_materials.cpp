// Wood, parquet, metals, crate boards, fabric, foliage, car paint, glass, cardboard, rubber,
// wallpaper, galvanised sheet.
#include "tex/texgen.h"
#include "tex/pbr.h"
#include <algorithm>
#include <cmath>

namespace tex {

// wood grain colour/height at local plank coords (a = along grain in m, b = across in m)
struct Grain { float tone, ring, pore; };
// ta = coordinate along the grain in tile space [0,1) (periodic with integer frequency fa),
// b = across the board in metres.
static Grain woodGrain(float ta, float b, uint32_t id, uint32_t seed, int fa) {
    float ph = (id & 1023) / 1023.0f * 50.0f;
    float warp = (fbmG(ta * fa, b * 3.0f + ph, fa, 3, seed + 1) - 0.5f) * 0.45f;
    float warp2 = (fbmG(ta * fa * 4, b * 18.0f + ph, fa * 4, 2, seed + 2) - 0.5f) * 0.5f;
    float d = b * 55.0f + warp * 6.0f + warp2 * 1.2f + ph;   // ring index across the board
    float ring = 0.5f + 0.5f * sinf(d * 6.2831853f);
    ring = ring * ring;
    float pore = fbmG(ta * fa * 2, b * 160.0f + ph, fa * 2, 2, seed + 3);
    float tone = fbmG(ta * fa, b * 4.0f + ph, fa, 2, seed + 4);
    return {tone, ring, pore};
}

// ---------------------------------------------------------------------------- wood
// Weathered boards (light, warm — props tint it with vertex colour). 2 m tile, 6 vertical
// boards: grain rings, knots, end checks, nail holes with rust, grey sun-bleached weathering.
void genWood(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    const int P = 6;
    struct Knot { float u, v, rad; };
    std::vector<Knot> knots;
    for (int k = 0; k < 7; k++) knots.push_back({r.f(), r.f(), r.range(0.006f, 0.014f)});
    Field weather = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 5, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float pu = u * P;
        int p = (int)pu;
        float fu = pu - p;
        uint32_t id = hashu(p, 0, seed);
        float b = fu * (2.0f / P);
        // knots distort the grain
        float kd = 1e9f, kx = 0, ky = 0;
        float kr = 0;
        for (const Knot& k : knots) {
            float dx = wrapd(u - k.u) * 2.0f, dy = wrapd(v - k.v) * 2.0f;
            float d = sqrtf(dx * dx * 4 + dy * dy);
            if (d < kd) { kd = d; kx = dx; ky = dy; kr = k.rad; }
        }
        float infl = smooth01(kr * 6, kr, kd);
        b += infl * kx * 0.6f;
        Grain g = woodGrain(v + infl * ky * 0.5f, b, id, seed, 3);
        float shade = 0.9f + ((id >> 10) & 255) / 255.0f * 0.2f;
        C3 light = hexc(0xd8c4a4), dark = hexc(0xa88a66);
        C3 col = mul3(mix3(light, dark, g.ring * 0.7f + (g.tone - 0.5f) * 0.6f), shade);
        float hgt = 0.6f - g.ring * 0.08f + (g.pore - 0.5f) * 0.06f;
        float knot = smooth01(kr, kr * 0.6f, kd);
        col = mix3(col, hexc(0x6a4a2e), knot * 0.85f);
        // board gaps
        float gap = smooth01(0.025f, 0.008f, std::min(fu, 1 - fu));
        col = mix3(col, hexc(0x3a2c1e), gap);
        hgt -= gap * 0.4f;
        // weathering: grey, raised grain
        float wr = smooth01(0.45f, 0.8f, weather.at(u, v));
        float lum = (col.r + col.g + col.b) / 3;
        col = mix3(col, mul3(C3{0.72f, 0.70f, 0.66f}, lum / 0.7f), wr * 0.6f);
        hgt += wr * (g.ring - 0.5f) * 0.1f;
        // end checks / splits along the grain
        float split = smooth01(0.006f, 0.0f, fabsf(fu - (0.2f + 0.6f * hash2(p, 9, seed)))) * smooth01(0.62f, 0.7f, nG(u * 0.1f, v, 6, seed + 7 + p, 2));
        col = mul3(col, 1 - split * 0.6f);
        hgt -= split * 0.3f;
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = 0.72f + wr * 0.15f + (g.pore - 0.5f) * 0.1f;
    });
    // nail holes with rust halos at board ends (v = 0.05 / 0.55)
    for (int p = 0; p < P; p++)
        for (float vy : {0.04f, 0.54f}) {
            float cx = (p + 0.5f) / P * n + r.range(-3, 3), cy = vy * n;
            int R = (int)(6 * n / 512.0f) + 2;
            for (int j = -R; j <= R; j++)
                for (int ii = -R; ii <= R; ii++) {
                    float d = sqrtf((float)(ii * ii + j * j)) / (n / 512.0f);
                    int idx = s.idx((int)cx + ii, (int)cy + j);
                    if (d < 1.6f) { s.setAlbedo(idx, 0.12f, 0.08f, 0.06f); s.h[idx] = 0.3f; }
                    else if (d < 6) s.mixAlbedo(idx, 0.45f, 0.28f, 0.16f, (1 - d / 6) * 0.6f);
                }
        }
}

// ---------------------------------------------------------------------------- parquet
// Soviet oak herringbone ("ёлочка"): 7 x 35 cm staves at 45°, varnished, worn dull paths.
// Tile = 20 lattice units -> exactly periodic (see the lattice derivation in the comments).
void genParquet(Surface& s, uint32_t seed) {
    const int n = s.n;
    const int k = 5;                 // stave length / width
    const float T = 20.0f;           // tile size in rotated-lattice units (A = sqrt2 * width)
    Field wear = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 1, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float px = u * T, py = v * T;
        // un-rotated herringbone frame in stave-width units; lattice (1,1),(k,-k); H at
        // [0,k)x[0,1), V at [0,1)x[1,1+k)
        float qx = px + py, qy = py - px;
        int Y = (int)floorf(qy);
        int nH = (int)floorf((qx - Y) / (2.0f * k));
        float lxH = qx - Y - 2.0f * k * nH;     // in [0, 2k)
        int m, nn, type;
        float la, lb;   // along / across within the stave (stave-width units)
        if (lxH < k) {
            type = 0; nn = nH; m = Y + nn * k;
            la = lxH; lb = qy - Y;
        } else {
            int X = (int)floorf(qx);
            float t = qy - 1.0f - X;
            int nv = (int)floorf(-t / (2.0f * k)) + 1;
            if (t + 2.0f * k * nv >= k) nv--;
            if (t + 2.0f * k * nv < 0) nv++;
            type = 1; nn = nv; m = X - nn * k;
            la = t + 2.0f * k * nn; lb = qx - X;
        }
        uint32_t id = hashu(wrapi(m, 20) * 2 + type, wrapi(nn, 4), seed);
        Grain g = woodGrain(la / k, lb * 0.07f, id, seed + 9, 1);
        float shade = 0.82f + ((id >> 8) & 255) / 255.0f * 0.3f;
        C3 c = mul3(mix3(hexc(0xa47a4c), hexc(0x6e4c30), g.ring * 0.5f + (g.tone - 0.5f) * 0.8f), shade);
        float e = std::min(std::min(la, k - la), std::min(lb, 1 - lb));
        float joint = smooth01(0.05f, 0.015f, e);
        c = mix3(c, hexc(0x3a2414), joint * 0.85f);
        float w = smooth01(0.45f, 0.85f, wear.at(u, v));
        c = mix3(c, mul3(c, 1.18f), w * 0.5f);         // varnish worn off -> paler, dull
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.6f - joint * 0.3f - g.ring * 0.03f + (g.pore - 0.5f) * 0.03f;
        s.rough[i] = lerpf(0.28f, 0.6f, w) + joint * 0.3f + (g.pore - 0.5f) * 0.06f;
    });
}

// ---------------------------------------------------------------------------- rust metal
// Heavily corroded steel: layered rust (orange/brown/black), pitting, flaking scale, remains of
// old paint, a few bare scraped spots.
void genRustMetal(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field paintF = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 4, seed + 1, 3);
        return nG(u + (w - 0.5f) * 0.2f, v + (w - 0.5f) * 0.2f, 5, seed + 2, 5);
    });
    s.each([&](int, int, int i, float u, float v) {
        float r1 = nG(u, v, 16, seed + 3, 5);
        float r2 = nG(u, v, 64, seed + 4, 3);
        float rr = nR(u, v, 8, seed + 5, 4);
        Voronoi pit = nV(u, v, 110, seed + 6);
        float pitting = ((pit.id & 3) == 0) ? smooth01(0.3f, 0.05f, pit.f1) : 0;
        C3 orange = hexc(0x9a4a1e), brown = hexc(0x5e301a), black = hexc(0x2a1c14), ochre = hexc(0xa8692e);
        C3 rc = mix3(brown, orange, smooth01(0.35f, 0.7f, r1));
        rc = mix3(rc, ochre, smooth01(0.6f, 0.85f, r2) * 0.5f);
        rc = mix3(rc, black, smooth01(0.7f, 0.95f, rr) * 0.5f + pitting * 0.6f);
        C3 col = mul3(rc, 0.9f + (r2 - 0.5f) * 0.3f);
        float hgt = 0.5f + (r1 - 0.5f) * 0.25f + (r2 - 0.5f) * 0.2f + rr * 0.1f - pitting * 0.3f;
        float rough = 0.82f + (r2 - 0.5f) * 0.15f;
        float metal = 0.15f;
        // remains of grey-green paint in islands with flaking edges
        float pm = paintF.at(u, v);
        float paint = smooth01(0.69f, 0.70f, pm);
        float rim = smooth01(0.015f, 0.0f, fabsf(pm - 0.695f));
        C3 pc = mul3(hexc(0x56604e), 0.9f + (r2 - 0.5f) * 0.2f);
        col = mix3(col, pc, paint);
        col = mix3(col, black, rim * 0.5f);
        hgt = lerpf(hgt, 0.7f, paint) + rim * 0.15f;
        rough = lerpf(rough, 0.6f, paint);
        metal = lerpf(metal, 0.0f, paint);
        // scraped bare steel
        float bare = smooth01(0.93f, 0.98f, nR(u * 1.5f, v * 0.5f, 12, seed + 7, 2)) * (1 - paint);
        col = mix3(col, hexc(0x8a8a88), bare * 0.8f);
        metal = lerpf(metal, 1.0f, bare);
        rough = lerpf(rough, 0.4f, bare);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
        s.metal[i] = metal;
    });
    streaks(s, r, 30, 0.5f, 0.3f, hexc(0x4a2412), 0.05f);
}

// ---------------------------------------------------------------------------- painted metal
// Light paint over steel (tinted by vertex colour: military green, white, blue...). Orange
// primer and rust where paint chipped, scratches to bare metal, bottom weathering, drips.
void genPaintedMetal(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field chipF = lowField(n / 2, [&](float u, float v) {
        float w = nG(u, v, 8, seed + 1, 3);
        return nG(u + (w - 0.5f) * 0.05f, v + (w - 0.5f) * 0.05f, 18, seed + 2, 5) + smooth01(0.7f, 1.0f, v) * 0.12f;
    });
    Field grime = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 3, 4) + smooth01(0.6f, 1.0f, v) * 0.4f; });
    Field region = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 10, 3) + smooth01(0.75f, 1.0f, v) * 0.3f; });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 128, seed + 4, 2);
        float orange = nG(u, v, 8, seed + 5, 3);   // orange-peel paint
        float k = 0.9f + (fine - 0.5f) * 0.04f + (orange - 0.5f) * 0.04f;
        C3 col = {k, k, k * 0.98f};
        float hgt = 0.65f + (orange - 0.5f) * 0.05f + (fine - 0.5f) * 0.02f;
        float rough = 0.42f + (fine - 0.5f) * 0.08f;
        float metal = 0;
        float cm = chipF.at(u, v);
        cm += (nG(u, v, 64, seed + 9, 2) - 0.5f) * 0.06f;   // ragged chip edges
        cm -= (1.0f - smooth01(0.45f, 0.7f, region.at(u, v))) * 0.2f;   // chips cluster in worn regions
        float primer = smooth01(0.79f, 0.795f, cm);
        float rust = smooth01(0.87f, 0.88f, cm + (fine - 0.5f) * 0.05f);
        float rim = smooth01(0.008f, 0.0f, fabsf(cm - 0.79f));   // thin paint edge around chips
        C3 rustC = mix3(hexc(0xae9482), hexc(0xbea48c), nG(u, v, 40, seed + 6, 2));   // light: multiplied by tints
        col = mix3(col, hexc(0xd2cabe), primer);       // primer / older paint layer (light, tint-friendly)
        col = mix3(col, rustC, rust);
        col = mul3(col, 1 - rim * 0.06f);
        hgt = lerpf(hgt, 0.6f, primer) - rust * 0.04f + rim * 0.03f;   // shallow: no dark cavity AO under tints
        rough = lerpf(rough, 0.7f, primer);
        rough = lerpf(rough, 0.88f, rust);
        // scratches to bare steel
        float sc = smooth01(0.95f, 0.995f, nR(u * 3.0f, v * 0.4f, 16, seed + 7, 2));
        float sc2 = smooth01(0.96f, 0.995f, nR(u * 0.5f + v * 0.5f, v * 2.0f - u, 20, seed + 8, 2));
        float scratch = std::max(sc, sc2) * (1 - rust);
        col = mix3(col, hexc(0xc8c8c4), scratch * 0.6f);
        metal = lerpf(metal, 0.35f, scratch);
        rough = lerpf(rough, 0.35f, scratch);
        hgt -= scratch * 0.02f;
        // grime (darker near the bottom of the tile)
        float g = smooth01(0.5f, 1.0f, grime.at(u, v));
        col = mul3(col, 1 - g * 0.1f);
        rough = lerpf(rough, 0.7f, g * 0.5f);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
        s.metal[i] = metal;
    });
    streaks(s, r, 6, 0.4f, 0.12f, hexc(0x9a7a60), 0.1f, 0.3f, 0.9f);
    streaks(s, r, 6, 0.3f, 0.08f, hexc(0x6a6660), 0.05f);
}

// ---------------------------------------------------------------------------- crate wood
// Olive-painted civil-defence crate boards: 4 horizontal boards per tile, worn paint showing
// raw wood at edges, stencil-like scuffs.
void genCrateWood(Surface& s, uint32_t seed) {
    const int n = s.n;
    Field wearF = lowField(n / 2, [&](float u, float v) { return nG(u, v, 6, seed + 1, 5); });
    s.each([&](int, int, int i, float u, float v) {
        float pv = v * 4;
        int p = (int)pv;
        float fv = pv - p;
        uint32_t id = hashu(p, 1, seed);
        Grain g = woodGrain(u, fv * 0.25f, id, seed + 2, 2);
        C3 woodC = mix3(hexc(0xc0a070), hexc(0x8a6a40), g.ring * 0.7f);
        float e = std::min(fv, 1 - fv);
        float edgeWear = smooth01(0.12f, 0.0f, e);
        float w = wearF.at(u, v) + edgeWear * 0.25f + (g.ring - 0.5f) * 0.1f;
        float bare = smooth01(0.68f, 0.72f, w);
        float tone = 0.92f + ((id & 255) / 255.0f) * 0.12f;
        C3 paint = mul3(hexc(0x55603a), tone * (0.95f + (g.pore - 0.5f) * 0.1f + g.ring * 0.04f));
        C3 col = mix3(paint, woodC, bare);
        float gap = smooth01(0.04f, 0.01f, e);
        col = mix3(col, hexc(0x1a1c12), gap);
        float dirt = smooth01(0.5f, 0.9f, nG(u, v, 4, seed + 3, 4));
        col = mul3(col, 1 - dirt * 0.2f);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = 0.6f - gap * 0.45f - bare * 0.05f - g.ring * 0.04f * bare;
        s.rough[i] = lerpf(0.65f, 0.85f, bare);
    });
}

// ---------------------------------------------------------------------------- fabric
// Woven cloth (tinted): twill weave, fibre fuzz, pilling, stains.
void genFabric(Surface& s, uint32_t seed) {
    const int n = s.n;
    const int threads = n / 4;   // weave cells per tile (resolution dependent but fine)
    s.each([&](int x, int y, int i, float u, float v) {
        float gx = u * threads, gy = v * threads;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        bool warpUp = ((ix + iy * 2) % 4) < 2;   // 2/2 twill
        float t = warpUp ? sinf(fy * 3.14159f) * (0.6f + 0.4f * sinf(fx * 3.14159f)) : sinf(fx * 3.14159f) * (0.6f + 0.4f * sinf(fy * 3.14159f));
        float fuzz = nG(u, v, 256, seed + 1, 2);
        float slub = nG(warpUp ? u * 0.05f : u, warpUp ? v : v * 0.05f, 64, seed + 2, 2);
        float k = 0.82f + t * 0.12f + (fuzz - 0.5f) * 0.08f + (slub - 0.5f) * 0.08f;
        float stain = smooth01(0.72f, 0.85f, nG(u, v, 3, seed + 3, 4));
        k *= 1 - stain * 0.07f;
        s.setAlbedo(i, k, k, k * 0.99f);
        s.h[i] = 0.4f + t * 0.4f + (fuzz - 0.5f) * 0.1f;
        s.rough[i] = 0.95f;
        s.ao[i] = 0.8f + t * 0.2f;
        (void)x; (void)y;
    });
}

// ---------------------------------------------------------------------------- foliage
// Leaf canopy card: overlapping leaves with veins, shade variation (opaque).
void genFoliage(Surface& s, uint32_t seed) {
    s.each([&](int, int, int i, float u, float v) {
        float best = 1e9f, lum = 0, vein = 0;
        float layer = 0;
        for (int l = 0; l < 4; l++) {
            Voronoi lv = nV(u + l * 0.37f, v + l * 0.61f, 14 + l * 4, seed + 10 + l, 1.0f);
            float ang = (lv.id & 1023) / 1023.0f * 6.28f;
            float dx = (u + l * 0.37f) * (14 + l * 4) - lv.px, dy = (v + l * 0.61f) * (14 + l * 4) - lv.py;
            float ca = cosf(ang), sa = sinf(ang);
            float a = dx * ca + dy * sa, b = -dx * sa + dy * ca;
            float shape = (a * a) / 0.42f + (b * b) / 0.13f;   // ellipse leaf
            if (shape < 1.0f && shape < best) {
                best = shape;
                lum = ((lv.id >> 10) & 255) / 255.0f;
                vein = smooth01(0.06f, 0.0f, fabsf(b)) + smooth01(0.04f, 0.0f, fabsf(fmodf(fabsf(a) * 6 + fabsf(b) * 4, 1.0f) - 0.5f) * 0.2f);
                layer = (float)l;
            }
        }
        C3 c;
        if (best < 1.0f) {
            c = mix3(hexc(0x3e6a2a), hexc(0x7aa048), lum);
            c = mul3(c, (0.75f + 0.25f * (1 - best)) * (1.0f - layer * 0.12f));
            c = mix3(c, hexc(0xa0c070), vein * 0.25f);
            s.h[i] = 0.5f + (1 - best) * 0.4f + layer * 0.1f;
            s.ao[i] = 0.8f + 0.2f * (1 - best);
        } else {
            c = hexc(0x1e3214);
            s.h[i] = 0.1f;
            s.ao[i] = 0.5f;
        }
        s.setAlbedo(i, c.r, c.g, c.b);
        s.rough[i] = 0.6f;
    });
}

// ---------------------------------------------------------------------------- car paint
// Faded Soviet car enamel (tinted by vertex colour): orange-peel, micro-scratches, dust,
// rust blisters, stone chips.
void genCarPaint(Surface& s, uint32_t seed) {
    Field dust = lowField(s.n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4) + v * 0.3f; });
    s.each([&](int, int, int i, float u, float v) {
        float peel = nG(u, v, 24, seed + 2, 2);
        float fine = nG(u, v, 200, seed + 3, 2);
        float fade = nG(u, v, 2, seed + 4, 3);
        float k = 0.9f + (fade - 0.5f) * 0.08f;
        C3 col = {k, k, k};
        float hgt = 0.6f + (peel - 0.5f) * 0.04f;
        float rough = 0.18f + (fade - 0.5f) * 0.1f;
        float sc = smooth01(0.97f, 0.995f, nR(u * 2.0f, v * 0.7f, 32, seed + 5, 2));
        col = mix3(col, C3{1, 1, 1}, sc * 0.25f);
        rough = lerpf(rough, 0.5f, sc);
        Voronoi ch = nV(u, v, 90, seed + 6);
        float chip = ((ch.id & 31) == 0) ? smooth01(0.2f, 0.12f, ch.f1) : 0;
        col = mix3(col, hexc(0x707070), chip);
        Voronoi bl = nV(u, v, 30, seed + 7);
        float blister = ((bl.id & 31) == 0 && v > 0.6f) ? smooth01(0.35f, 0.1f, bl.f1) : 0;
        col = mix3(col, hexc(0x7a3a1a), blister);
        hgt += blister * 0.2f - chip * 0.1f;
        rough = lerpf(rough, 0.85f, blister);
        float d = smooth01(0.5f, 1.0f, dust.at(u, v));
        col = mix3(col, hexc(0xa09888), d * 0.3f);
        rough = lerpf(rough, 0.7f, d * 0.6f);
        (void)fine;
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
}

// ---------------------------------------------------------------------------- glass
// Window glass detail map (alpha kept at 1, the vertex alpha decides opacity): dust film,
// smudges, rain spots, scratches — mostly in roughness.
void genGlass(Surface& s, uint32_t seed) {
    Field dirt = lowField(s.n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4) + v * 0.35f; });
    s.each([&](int, int, int i, float u, float v) {
        float d = smooth01(0.45f, 1.0f, dirt.at(u, v));
        Voronoi sp = nV(u, v, 60, seed + 2);
        float spot = ((sp.id & 3) == 0) ? smooth01(0.25f, 0.1f, sp.f1) : 0;
        float smudge = smooth01(0.6f, 0.8f, nG(u * 0.5f + v * 0.3f, v, 6, seed + 3, 3));
        float k = 1.0f - d * 0.12f - spot * 0.08f;
        s.setAlbedo(i, k, k, k * 0.98f);
        s.h[i] = 0.5f + spot * 0.05f;
        s.rough[i] = clamp01(0.04f + d * 0.25f + spot * 0.3f + smudge * 0.15f);
    });
}

// ---------------------------------------------------------------------------- cardboard
// Brown corrugated cardboard: flute ridges, kraft fibres, water stains, tape strip.
void genCardboard(Surface& s, uint32_t seed) {
    s.each([&](int, int, int i, float u, float v) {
        float flute = 0.5f + 0.5f * sinf(u * 6.2831853f * 96);
        float fib = nG(u * 0.3f, v, 160, seed + 1, 3);
        float st = nG(u, v, 3, seed + 2, 4);
        C3 c = mul3(hexc(0xb08a5a), 0.92f + (fib - 0.5f) * 0.2f + flute * 0.03f);
        float ring = smooth01(0.03f, 0.0f, fabsf(st - 0.68f));
        float wet = smooth01(0.66f, 0.72f, st);
        c = mix3(c, mul3(c, 0.75f), wet * 0.6f);
        c = mix3(c, hexc(0x6a4a2a), ring * 0.5f);
        float tape = smooth01(0.012f, 0.008f, fabsf(v - 0.5f) - 0.03f);
        c = mix3(c, hexc(0xc8a870), tape * 0.8f);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.5f + flute * 0.08f + (fib - 0.5f) * 0.05f + tape * 0.05f;
        s.rough[i] = lerpf(0.92f, 0.4f, tape);
    });
}

// ---------------------------------------------------------------------------- rubber
// Gas-mask rubber (tinted grey/green/black by vertex colour): moulded micro texture, talc
// bloom, cracks from age.
void genRubber(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    s.each([&](int, int, int i, float u, float v) {
        float mic = nG(u, v, 220, seed + 1, 2);
        float bloom = smooth01(0.55f, 0.85f, nG(u, v, 6, seed + 2, 4));
        float k = 0.8f + (mic - 0.5f) * 0.06f;
        C3 c = {k, k, k};
        c = mix3(c, C3{1.0f, 1.0f, 0.98f}, bloom * 0.25f);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.5f + (mic - 0.5f) * 0.15f;
        s.rough[i] = 0.55f + bloom * 0.3f + (mic - 0.5f) * 0.1f;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 20; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.02f, 0.06f)), 0.35f * n / 512.0f, 1.0f, 0.5f, 0);
    applyCracks(s, cr, 0.2f, 0.4f);
}

// ---------------------------------------------------------------------------- wallpaper
// Faded Soviet floral wallpaper (light, tinted): printed damask-like motif, seams every 53 cm,
// sun fading, torn corners, damp stains.
void genWallpaper(Surface& s, uint32_t seed) {
    Field damp = lowField(s.n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4) + v * 0.2f; });
    s.each([&](int, int, int i, float u, float v) {
        // 3 m tile (uvScale 1/3) -> 6 strips of 0.5 m; motif repeat 25 cm
        float su = u * 6;
        int strip = (int)su;
        float fu = su - strip;
        float mu = u * 12, mv = v * 12 + strip * 0.5f;
        float cx = mu - floorf(mu) - 0.5f, cy = mv - floorf(mv) - 0.5f;
        float rr = sqrtf(cx * cx + cy * cy);
        float ang = atan2f(cy, cx);
        float petal = 0.5f + 0.5f * cosf(ang * 5);
        float flower = smooth01(0.2f + petal * 0.12f, 0.15f + petal * 0.12f, rr);
        float stem = smooth01(0.02f, 0.0f, fabsf(cx + 0.05f * sinf(cy * 12))) * smooth01(0.25f, 0.3f, rr);
        float diamond = smooth01(0.03f, 0.0f, fabsf(fabsf(cx) + fabsf(cy) - 0.48f));
        float pm = std::max(flower * 0.8f, std::max(stem * 0.6f, diamond * 0.35f));
        float paper = nG(u, v, 200, seed + 2, 2);
        C3 bg = mul3(hexc(0xe8e0cc), 0.97f + (paper - 0.5f) * 0.05f);
        C3 ink = hexc(0xb8a888);
        C3 c = mix3(bg, ink, pm * 0.7f);
        float seam = smooth01(0.006f, 0.0f, std::min(fu, 1 - fu));
        c = mul3(c, 1 - seam * 0.2f);
        float dm = damp.at(u, v);
        float stain = smooth01(0.72f, 0.8f, dm);
        c = mix3(c, mul3(c, hexc(0xd0b888).r), stain * 0.5f);
        c = mix3(c, hexc(0x9a8458), smooth01(0.02f, 0.0f, fabsf(dm - 0.74f)) * 0.25f);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.5f + pm * 0.06f + (paper - 0.5f) * 0.05f + seam * 0.1f;
        s.rough[i] = 0.85f;
    });
}

// ---------------------------------------------------------------------------- galvanised
// Corrugated / flat galvanised steel (garages, sills, ducts): spangle crystals, white rust,
// red rust at the bottom.
void genGalvanized(Surface& s, uint32_t seed) {
    s.each([&](int, int, int i, float u, float v) {
        Voronoi sp = nV(u, v, 40, seed + 1, 1.0f);
        float sh = hash2((int)(sp.id & 0xffff), 1, seed);
        float wr = smooth01(0.55f, 0.85f, nG(u, v, 5, seed + 2, 4));
        float red = smooth01(0.72f, 0.95f, nG(u, v, 6, seed + 3, 4) + smooth01(0.8f, 1.0f, v) * 0.25f);
        C3 c = mul3(hexc(0xa8aaa8), 0.85f + sh * 0.25f);
        c = mix3(c, hexc(0xc8c8c0), wr * 0.6f);
        c = mix3(c, hexc(0x7a4422), red * 0.8f);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.5f + sh * 0.02f + red * 0.1f;
        s.metal[i] = lerpf(lerpf(0.9f, 0.4f, wr), 0.1f, red);
        s.rough[i] = lerpf(lerpf(0.35f + sh * 0.15f, 0.7f, wr), 0.85f, red);
    });
}

}  // namespace tex
