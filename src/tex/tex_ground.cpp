// Ground surfaces: asphalt, sidewalk slabs, grass, dirt, floor & wall tiles, water, linoleum,
// worn road paint.
#include "tex/texgen.h"
#include "tex/pbr.h"
#include <algorithm>
#include <cmath>

namespace tex {

// ---------------------------------------------------------------------------- asphalt
// 5 m tile: aggregate in bitumen, ravelled worn areas, alligator cracking, sealed cracks,
// rectangular repair patches, a pothole, oil stains (low roughness).
void genAsphalt(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field wearF = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 5); });
    Field alligF = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 2, 4); });
    Field oilF = lowField(n / 4, [&](float u, float v) {
        float w = nG(u, v, 4, seed + 3, 3);
        return nG(u + w * 0.1f, v, 6, seed + 4, 4);
    });
    // repair patches (axis aligned rectangles, wrap-aware)
    struct P { float x0, y0, w, h, tone; };
    std::vector<P> patches;
    for (int k = 0; k < 3; k++) patches.push_back({r.f(), r.f(), r.range(0.12f, 0.35f), r.range(0.08f, 0.25f), r.range(-0.05f, 0.05f)});
    float potX = r.f(), potY = r.f(), potR = r.range(0.025f, 0.045f);
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 256, seed + 5, 2);
        Voronoi st = nV(u, v, 180, seed + 6, 1.0f);   // ~2.8 cm stones
        float sh = hash2((int)(st.id & 0xffff), 1, seed);
        float stone = smooth01(0.42f, 0.25f, st.f1);
        float wr = wearF.at(u, v);
        float worn = smooth01(0.45f, 0.75f, wr);      // binder worn away -> exposed stones
        C3 binder = mul3(hexc(0x424245), 0.92f + (fine - 0.5f) * 0.25f);
        C3 stoneC = mix3(hexc(0x5a5854), hexc(0x85827c), sh);
        if (sh > 0.92f) stoneC = hexc(0x9a7a68);       // reddish granite chips
        float expose = stone * (0.25f + 0.75f * worn);
        C3 col = mix3(binder, stoneC, expose * 0.65f);
        col = mul3(col, 1.0f + (worn - 0.5f) * 0.12f);   // sun-bleached older surface
        float hgt = 0.5f + stone * 0.18f * (0.4f + worn) + (fine - 0.5f) * 0.1f;
        float rough = lerpf(0.88f, 0.72f, stone * worn);
        // alligator cracking: warped voronoi edges where the base failed
        float af = smooth01(0.6f, 0.72f, alligF.at(u, v));
        if (af > 0) {
            float wu = u + (nG(u, v, 8, seed + 7, 2) - 0.5f) * 0.03f, wv = v + (nG(u, v, 8, seed + 8, 2) - 0.5f) * 0.03f;
            Voronoi ac = nV(wu, wv, 28, seed + 9);
            float crack = smooth01(0.06f, 0.0f, ac.edge()) * af;
            col = mul3(col, 1 - crack * 0.6f);
            hgt -= crack * 0.3f;
            rough = lerpf(rough, 0.95f, crack);
        }
        // repair patches: darker smoother bitumen with a raised sealed rim
        for (const P& p : patches) {
            float dx = wrapd(u - p.x0 - p.w * 0.5f), dy = wrapd(v - p.y0 - p.h * 0.5f);
            float ex = fabsf(dx) - p.w * 0.5f, ey = fabsf(dy) - p.h * 0.5f;
            float e = std::max(ex, ey);
            if (e < 0.004f) {
                float in = smooth01(0.002f, -0.002f, e);
                float rim = smooth01(0.006f, 0.0f, fabsf(e)) ;
                C3 pc = mix3(mul3(hexc(0x343436), 0.95f + p.tone + (fine - 0.5f) * 0.2f), stoneC, stone * 0.3f);
                col = mix3(col, pc, in);
                col = mix3(col, hexc(0x1c1c1d), rim * 0.5f);
                hgt = lerpf(hgt, 0.52f + stone * 0.05f, in) + rim * 0.05f;
                rough = lerpf(rough, 0.8f, in);
                rough = lerpf(rough, 0.45f, rim);
            }
        }
        // pothole with loose gravel
        {
            float dx = wrapd(u - potX), dy = wrapd(v - potY) * 1.3f;
            float d = sqrtf(dx * dx + dy * dy) + (nG(u, v, 40, seed + 10, 2) - 0.5f) * 0.02f;
            float hole = smooth01(potR, potR * 0.7f, d);
            if (hole > 0) {
                C3 gc = mix3(hexc(0x4a4540), hexc(0x77706a), stone);
                col = mix3(col, gc, hole);
                hgt = lerpf(hgt, 0.15f + stone * 0.15f, hole);
                rough = lerpf(rough, 0.95f, hole);
            }
        }
        // oil stains (dark, smoother, glossy centre)
        float oil = smooth01(0.74f, 0.82f, oilF.at(u, v));
        col = mul3(col, 1 - oil * 0.3f);
        rough = lerpf(rough, 0.35f, oil * 0.8f);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    // long transverse / longitudinal cracks, partly sealed with tar
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 4; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.2f, 0.5f)), 0.6f * n / 512.0f, 1.0f, 0.3f, 2);
    applyCracks(s, cr, 0.35f, 0.6f, {0.4f, 0.4f, 0.4f});
    std::vector<float> seal((size_t)n * n, 0.0f);
    for (int c = 0; c < 2; c++) crackLine(seal, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.3f, 0.5f)), 1.8f * n / 512.0f, 1.0f, 0.2f, 0);
    s.each([&](int, int, int i, float, float) {
        float m = smooth01(0.2f, 0.6f, seal[i]);
        if (m <= 0) return;
        s.mixAlbedo(i, 0.1f, 0.1f, 0.105f, m * 0.7f);
        s.rough[i] = lerpf(s.rough[i], 0.3f, m);
        s.h[i] = lerpf(s.h[i], 0.55f, m);
    });
}

// ---------------------------------------------------------------------------- sidewalk
// 2 m tile of 0.5 m concrete slabs: per-slab tone & tilt, chipped corners, cracked slabs,
// dirt and weeds in the joints, gum spots.
void genSidewalk(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    const int K = 4;
    Field dirtF = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float gx = u * K, gy = v * K;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        uint32_t id = hashu(ix % K, iy % K, seed);
        float tone = ((id & 255) / 255.0f - 0.5f) * 0.2f + (((id >> 4) & 15) == 0 ? 0.12f : 0.0f);
        float tiltX = (((id >> 8) & 255) / 255.0f - 0.5f), tiltY = (((id >> 16) & 255) / 255.0f - 0.5f);
        float fine = nG(u, v, 160, seed + 2, 2);
        float mid = nG(u, v, 24, seed + 3, 3);
        float e = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)) * 0.5f;   // metres to edge
        // chipped corners/edges
        float chip = smooth01(0.6f, 0.85f, nG(u, v, 48, seed + 4, 3)) * 0.02f;
        float cx = std::min(fx, 1 - fx) * 0.5f, cy = std::min(fy, 1 - fy) * 0.5f;
        float cornerChip = ((id >> 24) & 3) == 0 ? smooth01(0.06f, 0.03f, cx + cy) : 0;
        float face = smooth01(0.004f, 0.009f, e - chip) * (1 - cornerChip);
        C3 slab = mul3(hexc(0xa3a29c), 0.92f + tone + (fine - 0.5f) * 0.12f + (mid - 0.5f) * 0.1f);
        Voronoi ag = nV(u, v, 300, seed + 5);
        float agg = smooth01(0.3f, 0.15f, ag.f1) * 0.5f;
        slab = mix3(slab, mul3(slab, 0.8f + hash2((int)(ag.id & 255), 3, seed) * 0.4f), agg);
        // joint: dark soil, sometimes moss/weeds
        float weed = smooth01(0.55f, 0.75f, nG(u, v, 30, seed + 6, 3));
        C3 joint = mix3(hexc(0x3a332a), hexc(0x4e6233), weed);
        C3 col = mix3(joint, slab, face);
        float hgt = lerpf(0.2f + weed * 0.2f, 0.62f + (tiltX * (fx - 0.5f) + tiltY * (fy - 0.5f)) * 0.12f + (fine - 0.5f) * 0.06f, face);
        float rough = lerpf(0.95f, 0.86f + (fine - 0.5f) * 0.08f, face);
        // dirt accumulated along the joints and in big areas
        float dirt = smooth01(0.5f, 0.85f, dirtF.at(u, v)) * 0.25f + smooth01(0.05f, 0.0f, e) * 0.2f;
        col = mix3(col, hexc(0x5a5045), dirt);
        // chewing gum / bitumen spots
        Voronoi gs = nV(u, v, 40, seed + 7);
        if ((gs.id & 31) == 0) {
            float g = smooth01(0.12f, 0.08f, gs.f1);
            col = mix3(col, hexc(0x3c3a38), g * 0.8f);
            rough = lerpf(rough, 0.5f, g);
            hgt += g * 0.05f;
        }
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 4; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.05f, 0.15f)), 0.7f * n / 512.0f, 1.3f, 0.3f, 1);
    applyCracks(s, cr, 0.3f, 0.55f);
}

// ---------------------------------------------------------------------------- grass
// 4 m tile: tufts (voronoi clumps), thousands of blades, clover, dry patches and bare soil.
void genGrass(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field bare = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 5); });
    Field dry = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 2, 4); });
    // base: soil + clump colours
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 128, seed + 3, 2);
        Voronoi cl = nV(u, v, 60, seed + 4);
        float ch = hash2((int)(cl.id & 0xffff), 1, seed);
        float clump = smooth01(0.7f, 0.1f, cl.f1);
        C3 soil = mul3(hexc(0x4f4232), 0.85f + (fine - 0.5f) * 0.4f);
        C3 g1 = hexc(0x41592a), g2 = hexc(0x5a7032), g3 = hexc(0x33472a);
        C3 gc = ch < 0.33f ? g1 : ch < 0.66f ? g2 : g3;
        float dr = smooth01(0.55f, 0.8f, dry.at(u, v));
        gc = mix3(gc, hexc(0x9a8a4e), dr * 0.7f);
        float b = smooth01(0.68f, 0.8f, bare.at(u, v)) * 0.8f;
        float cover = clump * (1 - b * 0.9f);
        C3 col = mix3(soil, mul3(gc, 0.75f), cover);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = 0.3f + cover * 0.25f + (fine - 0.5f) * 0.1f;
        s.rough[i] = lerpf(0.95f, 0.85f, cover);
        s.ao[i] = lerpf(1.0f, 0.75f, cover);
        s.metal[i] = b;   // temp: bare mask for blade density (reset below)
    });
    // blades: short tapered strokes, lighter tips
    int blades = n * n / 5;
    for (int k = 0; k < blades; k++) {
        float x = r.f() * n, y = r.f() * n;
        int i0 = s.idx((int)x, (int)y);
        float bareM = s.metal[i0];
        if (r.f() < bareM * 0.92f) continue;
        float ang = r.range(-3.14159f, 3.14159f);
        float len = r.range(3.0f, 9.0f) * n / 512.0f;
        float ch = r.f();
        float dr = smooth01(0.55f, 0.8f, dry.at(x / n, y / n));
        C3 c = ch < 0.4f ? hexc(0x4e6a30) : ch < 0.75f ? hexc(0x63793c) : hexc(0x3e5528);
        c = mix3(c, hexc(0xb0a060), dr * r.f() * 0.8f);
        float cx = cosf(ang), cy = sinf(ang);
        int steps = std::max(2, (int)len);
        for (int t = 0; t < steps; t++) {
            float tt = (float)t / steps;
            int idx = s.idx((int)(x + cx * t), (int)(y + cy * t));
            C3 cc = mul3(c, 0.7f + 0.5f * tt);
            s.mixAlbedo(idx, cc.r, cc.g, cc.b, 0.85f);
            s.h[idx] = std::max(s.h[idx], 0.55f + tt * 0.4f);
            s.ao[idx] = std::max(s.ao[idx], 0.8f + tt * 0.2f);
            s.rough[idx] = 0.75f;
        }
    }
    // clover leaves (small round triplets) and a few fallen leaves
    for (int k = 0; k < n / 3; k++) {
        float x = r.f() * n, y = r.f() * n, rad = r.range(1.2f, 2.2f) * n / 512.0f;
        for (int l = 0; l < 3; l++) {
            float a = l * 2.094f + r.f();
            float lx = x + cosf(a) * rad, ly = y + sinf(a) * rad;
            int R = (int)ceilf(rad);
            for (int j = -R; j <= R; j++)
                for (int ii = -R; ii <= R; ii++) {
                    if (ii * ii + j * j > rad * rad) continue;
                    int idx = s.idx((int)lx + ii, (int)ly + j);
                    s.setAlbedo(idx, 0.27f, 0.42f, 0.18f);
                    s.h[idx] = 0.8f;
                }
        }
    }
    for (size_t i = 0; i < s.metal.size(); i++) s.metal[i] = 0;
}

// ---------------------------------------------------------------------------- dirt
// Compacted soil: pebbles, dry mud cracks, small twigs, darker damp areas.
void genDirt(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    Field damp = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 5); });
    Field mudF = lowField(n / 4, [&](float u, float v) { return nG(u, v, 2, seed + 2, 4); });
    s.each([&](int, int, int i, float u, float v) {
        float fine = nG(u, v, 160, seed + 3, 3);
        float mid = nG(u, v, 20, seed + 4, 4);
        C3 col = mul3(mix3(hexc(0x7a6248), hexc(0x5e4a36), mid), 0.9f + (fine - 0.5f) * 0.35f);
        float hgt = 0.45f + (mid - 0.5f) * 0.3f + (fine - 0.5f) * 0.15f;
        float rough = 0.95f;
        // pebbles
        Voronoi pb = nV(u, v, 70, seed + 5);
        float ph = hash2((int)(pb.id & 0xffff), 2, seed);
        float density = nG(u, v, 4, seed + 9, 3);
        if (ph < 0.15f + smooth01(0.4f, 0.7f, density) * 0.4f) {
            float rad = 0.12f + hash2((int)(pb.id >> 8), 6, seed) * 0.33f;
            float p = smooth01(rad, rad * 0.6f, pb.f1);
            C3 pc = mix3(hexc(0x8a847a), hexc(0xb0a898), hash2((int)(pb.id >> 12), 4, seed));
            pc = mul3(pc, 0.85f + (fine - 0.5f) * 0.3f);
            col = mix3(col, pc, p);
            hgt = std::max(hgt, 0.5f + p * 0.35f * sqrtf(std::max(0.0f, 1 - pb.f1 / rad)));
            rough = lerpf(rough, 0.7f, p);
        }
        // dried mud polygons
        float mf = smooth01(0.6f, 0.7f, mudF.at(u, v));
        if (mf > 0) {
            Voronoi mc = nV(u, v, 24, seed + 6);
            float crack = smooth01(0.05f, 0.0f, mc.edge()) * mf;
            col = mix3(col, hexc(0x9a8468), mf * 0.3f);
            col = mul3(col, 1 - crack * 0.5f);
            hgt -= crack * 0.25f;
        }
        float dm = smooth01(0.55f, 0.8f, damp.at(u, v));
        col = mul3(col, 1 - dm * 0.3f);
        rough = lerpf(rough, 0.75f, dm);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    // twigs
    for (int k = 0; k < 30; k++) {
        float x = r.f() * n, y = r.f() * n, a = r.f() * 6.28f, len = r.range(10, 30) * n / 512.0f;
        for (int t = 0; t < (int)len; t++) {
            int idx = s.idx((int)(x + cosf(a) * t), (int)(y + sinf(a) * t));
            s.setAlbedo(idx, 0.25f, 0.19f, 0.13f);
            s.h[idx] = 0.75f;
        }
    }
}

// ---------------------------------------------------------------------------- floor tiles
// 2 m tile of 8x8 glazed ceramic floor tiles (25 cm), two colours in a checker, grimy grout,
// chipped edges, a few cracked tiles, traffic wear (dull band).
void genFloorTiles(Surface& s, uint32_t seed, unsigned ca, unsigned cb) {
    Rng r(seed);
    const int n = s.n;
    const int K = 8;
    Field grime = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4); });
    C3 A = hexc(ca), B = hexc(cb);
    s.each([&](int, int, int i, float u, float v) {
        float gx = u * K, gy = v * K;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        uint32_t id = hashu(ix, iy, seed);
        bool alt = ((ix + iy) & 1) != 0;
        C3 tc = alt ? B : A;
        tc = mul3(tc, 0.95f + ((id & 255) / 255.0f) * 0.08f);
        float fine = nG(u, v, 256, seed + 2, 2);
        float speck = nG(u, v, 400, seed + 3, 1);
        tc = mul3(tc, 0.97f + (speck - 0.5f) * 0.12f);
        float e = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)) * 0.25f;   // metres
        float chip = smooth01(0.7f, 0.85f, nG(u, v, 64, seed + 4, 3)) * 0.006f;
        float face = smooth01(0.0025f, 0.004f, e - chip);
        float chipZone = smooth01(0.0025f, 0.004f, e) - face;   // ceramic body exposed by chips
        C3 grout = mul3(hexc(0x55504a), 0.9f + (fine - 0.5f) * 0.4f);
        C3 col = mix3(grout, tc, face);
        col = mix3(col, hexc(0xb8ae9e), std::max(0.0f, chipZone) * 0.8f);
        float tiltX = (((id >> 8) & 255) / 255.0f - 0.5f) * 0.04f, tiltY = (((id >> 16) & 255) / 255.0f - 0.5f) * 0.04f;
        float hgt = lerpf(0.3f, 0.7f + tiltX * (fx - 0.5f) + tiltY * (fy - 0.5f), face);
        float g = grime.at(u, v);
        float wear = smooth01(0.4f, 0.8f, g);
        col = mix3(col, hexc(0x6a6054), wear * 0.2f + smooth01(0.03f, 0.0f, e) * 0.3f);
        float rough = lerpf(0.92f, lerpf(0.12f, 0.45f, wear) + (fine - 0.5f) * 0.05f, face);
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 5; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.03f, 0.1f)), 0.4f * n / 512.0f, 1.2f, 0.25f, 1);
    applyCracks(s, cr, 0.25f, 0.6f);
}

// ---------------------------------------------------------------------------- wall tiles
// 150 mm glazed white wall tiles (tinted by vertex colour): wavy glaze, grimy grout, cracks,
// a couple of missing tiles exposing combed cement adhesive, rust stains.
void genWallTiles(Surface& s, uint32_t seed) {
    Rng r(seed);
    const int n = s.n;
    const int K = 11;                       // 1/0.6 m tile / 0.152 m
    Field grime = lowField(n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 4) + v * 0.2f; });
    int miss1x = r.irange(0, K - 1), miss1y = r.irange(0, K - 1), miss2x = r.irange(0, K - 1), miss2y = r.irange(0, K - 1);
    s.each([&](int, int, int i, float u, float v) {
        float gx = u * K, gy = v * K;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        uint32_t id = hashu(ix, iy, seed);
        float fine = nG(u, v, 256, seed + 2, 2);
        float wav = nG(u, v, 44, seed + 3, 2);
        float tone = 0.93f + ((id & 255) / 255.0f) * 0.05f;
        C3 tc = {tone, tone * 0.995f, tone * 0.985f};
        float e = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)) * 0.152f;
        float face = smooth01(0.0012f, 0.0025f, e);
        float bevel = smooth01(0.0012f, 0.006f, e);
        C3 grout = mul3(hexc(0x9a968c), 0.85f + (fine - 0.5f) * 0.3f);
        float gm = grime.at(u, v);
        grout = mul3(grout, 1 - smooth01(0.4f, 0.9f, gm) * 0.45f);
        C3 col = mix3(grout, tc, face);
        float hgt = lerpf(0.35f, 0.6f + bevel * 0.12f + (wav - 0.5f) * 0.06f, face);
        float rough = lerpf(0.9f, 0.1f + smooth01(0.5f, 0.9f, gm) * 0.15f, face);
        col = mix3(col, mul3(col, 0.85f), smooth01(0.6f, 0.95f, gm) * 0.4f * face);
        bool missing = (ix == miss1x && iy == miss1y) || (ix == miss2x && iy == miss2y);
        if (missing) {
            float comb = 0.5f + 0.5f * sinf(fy * 60.0f + (fine - 0.5f) * 2);
            col = mul3(hexc(0x8a857a), 0.85f + comb * 0.15f + (fine - 0.5f) * 0.2f);
            hgt = 0.15f + comb * 0.08f;
            rough = 0.95f;
        }
        s.setAlbedo(i, col.r, col.g, col.b);
        s.h[i] = hgt;
        s.rough[i] = rough;
    });
    std::vector<float> cr((size_t)n * n, 0.0f);
    for (int c = 0; c < 6; c++) crackLine(cr, n, r, r.f() * n, r.f() * n, r.f() * 6.28f, (int)(n * r.range(0.03f, 0.12f)), 0.35f * n / 512.0f, 1.0f, 0.3f, 1);
    applyCracks(s, cr, 0.2f, 0.6f);
    streaks(s, r, 8, 0.3f, 0.2f, hexc(0x8a5a30), 0.2f);
}

// ---------------------------------------------------------------------------- water
void genWater(Surface& s, uint32_t seed) {
    s.each([&](int, int, int i, float u, float v) {
        float w = nG(u, v, 4, seed + 1, 3);
        float rip = nG(u + (w - 0.5f) * 0.2f, v, 12, seed + 2, 4);
        float k = rip;
        s.setAlbedo(i, 0.16f + k * 0.08f, 0.24f + k * 0.08f, 0.24f + k * 0.07f);
        s.a[i] = 0.8f;
        s.h[i] = rip;
        s.rough[i] = 0.04f;
    });
}

// ---------------------------------------------------------------------------- linoleum
// Soviet brown "parquet-print" linoleum, scuffed and worn to the backing in places.
void genLinoleum(Surface& s, uint32_t seed) {
    Field wear = lowField(s.n / 4, [&](float u, float v) { return nG(u, v, 3, seed + 1, 5); });
    s.each([&](int, int, int i, float u, float v) {
        // printed parquet squares (25 cm, alternating direction)
        float gx = u * 8, gy = v * 8;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        bool hor = ((ix + iy) & 1) == 0;
        float along = hor ? fx : fy, across = hor ? fy : fx;
        int strip = (int)(across * 4);
        float grain = nG(hor ? u * 0.3f : u, hor ? v : v * 0.3f, 64, seed + 2 + strip, 3);
        C3 c = mix3(hexc(0x8a5a32), hexc(0x6a4024), grain);
        c = mul3(c, 0.92f + hash2(ix * 4 + strip, iy, seed) * 0.16f);
        float line = smooth01(0.03f, 0.0f, std::min(fabsf(fmodf(across * 4, 1.0f)), 1 - fmodf(across * 4, 1.0f)));
        float edge = smooth01(0.02f, 0.0f, std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)));
        c = mul3(c, 1 - (line * 0.25f + edge * 0.35f));
        (void)along;
        float w = smooth01(0.55f, 0.85f, wear.at(u, v));
        float through = smooth01(0.8f, 0.82f, wear.at(u, v) + (nG(u, v, 60, seed + 3, 2) - 0.5f) * 0.1f);
        c = mix3(c, mul3(c, 1.25f), w * 0.4f);
        c = mix3(c, hexc(0x5a5048), through);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.6f - through * 0.1f + (grain - 0.5f) * 0.02f;
        s.rough[i] = lerpf(0.35f, 0.7f, w) + through * 0.2f;
    });
}

// ---------------------------------------------------------------------------- road paint
// Worn white marking paint over asphalt (for lane/crossing boxes): paint gone in the wheel
// tracks, aggregate showing through.
void genRoadPaint(Surface& s, uint32_t seed) {
    Field wear = lowField(s.n / 4, [&](float u, float v) { return nG(u, v, 4, seed + 1, 5); });
    s.each([&](int, int, int i, float u, float v) {
        Voronoi st = nV(u, v, 120, seed + 2, 1.0f);
        float stone = smooth01(0.42f, 0.25f, st.f1);
        float fine = nG(u, v, 128, seed + 3, 2);
        float wr = wear.at(u, v) + (fine - 0.5f) * 0.25f + stone * 0.1f;
        float paint = smooth01(0.80f, 0.74f, wr);
        C3 asph = mix3(hexc(0x303032), hexc(0x77746f), stone * 0.7f);
        C3 pc = mul3(hexc(0xe8e6de), 0.92f + (fine - 0.5f) * 0.1f);
        C3 c = mix3(asph, pc, paint);
        s.setAlbedo(i, c.r, c.g, c.b);
        s.h[i] = 0.5f + stone * 0.15f + paint * 0.1f;
        s.rough[i] = lerpf(0.88f, 0.6f, paint);
    });
}

}  // namespace tex
