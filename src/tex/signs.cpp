// Text signs, crate labels, machinery panels (rendered with the Cyrillic UI font).
#include "tex/texgen.h"
#include <cstdio>
#include "tex/tex_common.h"
#include "tex/pbr.h"
#include "core/assets.h"
#include "core/i18n.h"
#include "core/platform.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <vector>
#include <string>

namespace tex {
using namespace detail;

static std::map<std::string, gfx::MatId> g_signCache;

// High-resolution sign fonts (the UI font atlas is 48 px; signs need ~64-140 px glyphs, so
// text rendered from it was upscaled and soft). Loaded lazily at 128 px and downsampled by
// ImageTextEx -> crisp antialiased lettering.
static Font g_signFont[2] = {};
static const Font& signFont(bool bold) {
    Font& f = g_signFont[bold ? 1 : 0];
    if (f.glyphCount == 0) {
        std::vector<int> cp;
        for (int c = 32; c < 127; c++) cp.push_back(c);
        for (int c = 0xA0; c <= 0xFF; c++) cp.push_back(c);
        for (int c = 0x400; c <= 0x45F; c++) cp.push_back(c);
        for (int c : {0x490, 0x491, 0x2013, 0x2014, 0x2116, 0x2190, 0x2191, 0x2192, 0x2193, 0x00B7, 0x00B3, 0x2022, 0x26A0})
            cp.push_back(c);
        f = LoadFontEx(core::assetPath(bold ? "fonts/DejaVuSans-Bold.ttf" : "fonts/DejaVuSans.ttf").c_str(), 128, cp.data(), (int)cp.size());
        if (f.glyphCount == 0 || !f.glyphs) f = core::uiFont(bold);
    }
    return f;
}

static void drawTextFit(Image& img, const std::string& text, Rectangle box, float size, Color fg, bool bold) {
    const Font& f = signFont(bold);
    const std::string& t = core::tr(text);
    float sp = size * 0.02f;
    Vector2 m = MeasureTextEx(f, t.c_str(), size, sp);
    if (m.x > box.width) { size *= box.width / m.x; sp = size * 0.02f; m = MeasureTextEx(f, t.c_str(), size, sp); }
    ImageDrawTextEx(&img, f, t.c_str(), {box.x + (box.width - m.x) / 2, box.y + (box.height - m.y) / 2}, size, sp, fg);
}

// Text coverage mask (0..1 per pixel, w x h), text fitted & centred in box.
static std::vector<float> textMask(const std::string& text, int w, int h, Rectangle box, float size, bool bold) {
    std::vector<float> m((size_t)w * h, 0.0f);
    const Font& f = signFont(bold);
    const std::string& t = core::tr(text);
    float sp = size * 0.03f;
    Vector2 ms = MeasureTextEx(f, t.c_str(), size, sp);
    if (ms.x > box.width) { size *= box.width / ms.x; sp = size * 0.03f; ms = MeasureTextEx(f, t.c_str(), size, sp); }
    if (t.empty()) return m;
    Image ti = ImageTextEx(f, t.c_str(), size, sp, WHITE);
    ImageFormat(&ti, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int ox = (int)(box.x + (box.width - ti.width) / 2), oy = (int)(box.y + (box.height - ti.height) / 2);
    const Color* p = (const Color*)ti.data;
    for (int y = 0; y < ti.height; y++)
        for (int x = 0; x < ti.width; x++) {
            int X = ox + x, Y = oy + y;
            if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
            m[(size_t)Y * w + X] = p[y * ti.width + x].a / 255.0f;
        }
    UnloadImage(ti);
    return m;
}

// multi-line variant: lines split on '\n', stacked in the box (each line fitted separately)
static std::vector<float> textMaskLines(const std::string& text, int w, int h, Rectangle box, float size, bool bold) {
    std::vector<std::string> lines;
    size_t st = 0;
    for (;;) {
        size_t p = text.find('\n', st);
        lines.push_back(text.substr(st, p == std::string::npos ? std::string::npos : p - st));
        if (p == std::string::npos) break;
        st = p + 1;
    }
    std::vector<float> m((size_t)w * h, 0.0f);
    float lh = box.height / lines.size();
    for (size_t k = 0; k < lines.size(); k++) {
        std::vector<float> l = textMask(lines[k], w, h, {box.x, box.y + lh * k, box.width, lh}, std::min(size, lh * 0.95f), bold);
        for (size_t i = 0; i < m.size(); i++) m[i] = std::max(m[i], l[i]);
    }
    return m;
}

static std::vector<float> blurMask(const std::vector<float>& m, int w, int h, int r) {
    std::vector<float> t(m.size()), o(m.size());
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float a = 0; int c = 0;
            for (int k = -r; k <= r; k++) { int xx = x + k; if (xx >= 0 && xx < w) { a += m[(size_t)y * w + xx]; c++; } }
            t[(size_t)y * w + x] = a / c;
        }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float a = 0; int c = 0;
            for (int k = -r; k <= r; k++) { int yy = y + k; if (yy >= 0 && yy < h) { a += t[(size_t)yy * w + x]; c++; } }
            o[(size_t)y * w + x] = a / c;
        }
    return o;
}

// debug: DIGGER_DUMP_TEXTURES=<dir> also writes sign / decal images
static void dumpSign(const Image& img, const std::string& name) {
    const char* dir = getenv("DIGGER_DUMP_TEXTURES");
    if (!dir || !*dir) return;
    std::string n;
    for (unsigned char c : name) n += (isalnum(c) ? (char)c : '_');
    ExportImage(img, (std::string(dir) + "/sign_" + n + ".png").c_str());
}

static C3 toC3(Color c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f}; }

// Signs: painted enamel / sheet-metal plates (non-emissive) or back-lit light boxes (emissive).
// Rendered at 2x the requested size (capped) for crisp lettering in close-ups.
static Image signImageEx(const std::string& text, Color bgc, Color fgc, int w0, int h0, bool border, bool lightbox) {
    int ss = (w0 * h0 <= 512 * 192) ? 2 : 1;
    int w = w0 * ss, h = h0 * ss;
    uint32_t seed = 7919u;
    for (char c : text) seed = seed * 31u + (unsigned char)c;
    seed ^= (uint32_t)w0 * 2654435761u;
    Rng r(seed);
    C3 bg = toC3(bgc), fg = toC3(fgc);
    int b = border ? std::max(3, h / 14) : 0;
    float pad = border ? b * 2.2f : h * 0.08f;
    std::vector<float> tm = textMask(text, w, h, {pad + w * 0.03f, pad * 0.6f, w - 2 * pad - w * 0.06f, h - pad * 1.2f}, h * 0.56f, true);
    std::vector<float> glow;
    if (lightbox) glow = blurMask(tm, w, h, std::max(2, h / 24));
    std::vector<float> shadow = blurMask(tm, w, h, std::max(1, h / 64));
    Image img = GenImageColor(w, h, bgc);
    Color* px = (Color*)img.data;
    float fx = 1.0f / w, fy = 1.0f / h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t i = (size_t)y * w + x;
            float u = x * fx, v = y * fy;
            float fine = fbmG(u * 64, v * 64 * h / (float)w + 3, 0, 2, seed + 1);
            float big = fbmG(u * 4, v * 4 * h / (float)w, 0, 3, seed + 2);
            C3 c = bg;
            // plate: subtle vertical gradient (light box: brighter centre), noise
            if (lightbox) {
                float dx = (u - 0.5f) * 2, dy = (v - 0.5f) * 2;
                c = mul3(c, 1.15f - 0.25f * (dx * dx * 0.5f + dy * dy));
            } else {
                c = mul3(c, 1.04f - v * 0.08f + (fine - 0.5f) * 0.06f + (big - 0.5f) * 0.08f);
            }
            // text drop shadow / emboss + lettering (paint wears off on old plates)
            float ta = tm[i];
            if (!lightbox) {
                float sh = (x >= ss * 2 && y >= ss * 2) ? shadow[i - ss * 2 - (size_t)ss * 2 * w] : 0;
                c = mul3(c, 1 - sh * 0.35f);
                float wear = smooth01(0.7f, 0.78f, fbmG(u * 40, v * 40 * h / (float)w, 0, 3, seed + 3));
                ta *= 1 - wear * 0.6f;
                c = mix3(c, fg, ta);
            } else {
                c = mix3(c, mix3(c, fg, 0.6f), glow[i] * 0.8f);
                c = mix3(c, mix3(fg, C3{1, 1, 1}, 0.35f), ta);
            }
            // border: dark rim, thin inner line in the text colour
            if (border) {
                int e = std::min(std::min(x, w - 1 - x), std::min(y, h - 1 - y));
                if (e < b) c = mul3(lightbox ? C3{0.1f, 0.1f, 0.11f} : mix3(bg, C3{0.05f, 0.05f, 0.05f}, 0.8f), 0.9f + (fine - 0.5f) * 0.3f);
                else if (e >= b + b / 2 && e < b + b / 2 + std::max(1, ss)) c = mix3(c, fg, lightbox ? 0.35f : 0.7f);
                // screws in the corners
                for (int k = 0; k < 4; k++) {
                    float cx = (k & 1) ? w - b * 0.5f : b * 0.5f, cy = (k & 2) ? h - b * 0.5f : b * 0.5f;
                    float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
                    if (d < b * 0.38f) c = mul3(C3{0.6f, 0.6f, 0.58f}, 0.7f + 0.3f * (1 - d / (b * 0.38f)));
                }
            }
            // weathering on painted plates: dirt from the top edge, rust at the rim, chips
            if (!lightbox) {
                float dirt = smooth01(0.55f, 0.85f, big) * 0.25f + smooth01(0.25f, 0.0f, v) * 0.1f;
                c = mix3(c, C3{0.25f, 0.22f, 0.18f}, dirt);
                float chip = smooth01(0.8f, 0.82f, fbmG(u * 24, v * 24 * h / (float)w, 0, 4, seed + 4));
                int e = std::min(std::min(x, w - 1 - x), std::min(y, h - 1 - y));
                float edgeF = 1 - std::min(1.0f, e / (float)(b * 2 + 4 * ss));
                chip = std::max(chip, smooth01(0.82f, 0.86f, fine * 0.7f + edgeF * 0.42f) * 0.9f);
                c = mix3(c, C3{0.32f, 0.2f, 0.13f}, chip);
            } else {
                float dust = smooth01(0.6f, 0.9f, big) * 0.12f;
                c = mul3(c, 1 - dust);
            }
            px[i] = Color{clampByte(c.r * 255), clampByte(c.g * 255), clampByte(c.b * 255), 255};
        }
    (void)r;
    return img;
}

Image signImage(const std::string& text, Color bg, Color fg, int w, int h, bool border) {
    return signImageEx(text, bg, fg, w, h, border, false);
}

gfx::MatId signMaterial(const std::string& text, Color bg, Color fg, int w, int h, bool emissive, bool border) {
    char key[256];
    snprintf(key, sizeof key, "%s|%02x%02x%02x|%02x%02x%02x|%d|%d|%d|%d", text.c_str(), bg.r, bg.g, bg.b, fg.r, fg.g, fg.b, w, h, emissive, border);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    gfx::MaterialDesc d;
    Image si = signImageEx(text, bg, fg, w, h, border, emissive);
    dumpSign(si, std::to_string(g_signCache.size()) + "_" + std::to_string(w) + "x" + std::to_string(h));
    d.albedo = upload(si, false);
    d.emissive = emissive ? 0.9f : 0.0f;
    d.roughness = emissive ? 0.25f : 0.5f;   // light box acrylic / enamel paint
    d.metallic = 0.0f;
    d.uvScale = 1;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

// ------------------------------------------------------------------ decals
// Transparent cards (albedo.a = coverage). Cached per kind+variant.
static Image decalImage(Decal kind, uint32_t var) {
    Rng r(var * 7919u + (uint32_t)kind * 104729u + 1);
    const int W = 512, H = kind == Decal::Poster ? 704 : (kind == Decal::Graffiti ? 256 : 512);
    std::vector<float> a((size_t)W * H, 0.0f);
    std::vector<C3> col((size_t)W * H, C3{0, 0, 0});
    auto at = [&](int x, int y) { return (size_t)y * W + x; };
    switch (kind) {
        case Decal::Graffiti: {
            static const char* tags[] = {"ЦОЙ ЖИВ", "ДИГГЕР", "ГП-5", "СТАЛКЕР", "ЗЕНИТ", "КИНО", "ПТУ-14", "Z0NA"};
            static const unsigned cols[] = {0x2a2a2a, 0xb02020, 0x2050b0, 0x30a040, 0xd0d0d0, 0x8030a0};
            std::string t = tags[var % 8];
            C3 c = hexc(cols[(var / 8 + var) % 6]);
            std::vector<float> m = textMask(t, W, H, {20, 30, W - 40.0f, H - 80.0f}, H * 0.6f, true);
            // spray: soft overspray halo + speckles + drips
            std::vector<float> halo = blurMask(m, W, H, 6);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    float sp = (hashu(x, y, var) & 255) / 255.0f;
                    float v = std::max(m[at(x, y)], halo[at(x, y)] * 0.5f * (sp > 0.4f ? 1.f : 0.3f));
                    a[at(x, y)] = v * 0.92f;
                    col[at(x, y)] = c;
                }
            for (int d = 0; d < 14; d++) {
                int x = r.irange(30, W - 30), y0 = 0;
                for (int y = H - 1; y > 0; y--) if (m[at(x, y)] > 0.5f) { y0 = y; break; }
                if (!y0) continue;
                int len = r.irange(10, 60);
                for (int k = 0; k < len && y0 + k < H; k++)
                    for (int dx = -1; dx <= 1; dx++) {
                        float t = 1 - (float)k / len;
                        size_t i = at(std::clamp(x + dx, 0, W - 1), y0 + k);
                        a[i] = std::max(a[i], 0.85f * t * (dx == 0 ? 1.f : 0.5f));
                        col[i] = c;
                    }
            }
            break;
        }
        case Decal::Poster: {
            static const char* heads[] = {"ГРАЖДАНСКАЯ\nОБОРОНА", "ПРОПАЛ\nЧЕЛОВЕК", "КУПЛЮ\nПРОТИВОГАЗЫ", "СЛАВА\nТРУДУ!"};
            static const char* subs[] = {"ПРИ СИГНАЛЕ «ВНИМАНИЕ ВСЕМ!»\nВКЛЮЧИ РАДИО", "ВИДЕВШИХ ПРОСЬБА\nСООБЩИТЬ", "ДОРОГО · ТЕЛ. 2-14-85",
                                         "ПЯТИЛЕТКУ — В ЧЕТЫРЕ ГОДА!"};
            static const unsigned paper[] = {0xe6dcc0, 0xeeeae0, 0xd8e0e8, 0xe8d8b0};
            static const unsigned ink[] = {0xa01818, 0x202020, 0x1a3a80, 0xb01010};
            int k = var % 4;
            C3 pc = hexc(paper[k]), ic = hexc(ink[k]);
            std::vector<float> m1 = textMaskLines(heads[k], W, H, {30, 40, W - 60.0f, 260}, 110, true);
            std::vector<float> m2 = textMaskLines(subs[k], W, H, {30, 330, W - 60.0f, 110}, 40, false);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    float u = (float)x / W, v = (float)y / H;
                    float fine = fbmG(u * 60, v * 80, 0, 2, var + 3);
                    float big = fbmG(u * 4, v * 5, 0, 3, var + 4);
                    // torn, ragged outline: alpha falls off at a noisy border
                    float e = std::min(std::min(u, 1 - u), std::min(v, 1 - v)) * 40 + (big - 0.5f) * 3;
                    float torn = smooth01(0.2f, 0.6f, e - (k == 1 && u > 0.7f && v < 0.2f ? 6.f : 0.f));
                    C3 c = mul3(pc, 0.95f + (fine - 0.5f) * 0.12f);
                    c = mix3(c, ic, std::max(m1[at(x, y)], m2[at(x, y)] * 0.9f));
                    if (k == 0 || k == 3) { // red stripe / star motif area
                        if (v > 0.68f && v < 0.92f && fabsf(u - 0.5f) < 0.36f) {
                            float R = 0.12f * H, sx = (u - 0.5f) * W / R, sy = (v - 0.8f) * H / R;
                            float ang = atan2f(sx, -sy), rr = sqrtf(sx * sx + sy * sy);
                            float star = rr < 0.38f + 0.55f * powf(fabsf(cosf(ang * 2.5f)), 6.0f) ? 1.f : 0.f;
                            c = mix3(c, ic, star * 0.9f);
                        }
                    } else if (v > 0.66f && v < 0.94f) {
                        // "photo" block: halftone grey
                        float hf = 0.5f + 0.5f * sinf(x * 0.9f) * sinf(y * 0.9f);
                        if (fabsf(u - 0.5f) < 0.3f) c = mix3(c, C3{0.3f, 0.3f, 0.3f}, 0.3f + big * 0.5f * hf);
                    }
                    // ageing: yellowing, water stain, dirt
                    c = mix3(c, hexc(0xb89a60), smooth01(0.5f, 0.9f, big) * 0.35f);
                    c = mul3(c, 1 - smooth01(0.6f, 0.8f, fbmG(u * 8, v * 8, 0, 3, var + 5)) * 0.2f);
                    a[at(x, y)] = torn;
                    col[at(x, y)] = c;
                }
            break;
        }
        case Decal::Leak:
        case Decal::Soot: {
            bool leak = kind == Decal::Leak;
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    float u = (float)x / W, v = (float)y / H;
                    float n1 = fbmG(u * 6, v * 3, 0, 4, var + 11);
                    float sx = (u - 0.5f) * 2;
                    // leak: narrow at the top, spreading downwards; soot: plume spreading upwards
                    float vv = leak ? v : 1 - v;
                    float wdt = 0.15f + vv * 0.6f;
                    float shape = smooth01(wdt, wdt * 0.4f, fabsf(sx) + (n1 - 0.5f) * 0.5f) * smooth01(1.0f, 0.45f, vv) * smooth01(0.0f, 0.08f, vv);
                    float streak = leak ? fbmG(u * 40, v * 2, 0, 2, var + 12) : 0.5f;
                    float alpha = shape * (0.45f + 0.35f * streak);
                    float tide = leak ? smooth01(0.08f, 0.0f, fabsf(shape - 0.25f)) * 0.12f : 0;
                    a[at(x, y)] = clamp01(alpha + tide);
                    col[at(x, y)] = leak ? mix3(hexc(0x6a5032), hexc(0x3a2a1c), tide * 2 + n1 * 0.3f) : mul3(hexc(0x1a1816), 0.8f + n1 * 0.4f);
                }
            break;
        }
        case Decal::Crack:
        default: {
            std::vector<float> m((size_t)W * H, 0.0f);
            for (int c = 0; c < 3; c++) crackLine(m, W, r, W * 0.5f, H * 0.5f, r.f() * 6.28f, r.irange(150, 300), 2.0f, 1.0f, 0.35f, 2);
            std::vector<float> halo = blurMask(m, W, H, 3);
            for (size_t i = 0; i < m.size(); i++) {
                a[i] = std::max(m[i], halo[i] * 0.35f);
                col[i] = m[i] > 0.3f ? C3{0.08f, 0.07f, 0.06f} : C3{0.35f, 0.33f, 0.3f};
            }
            break;
        }
    }
    Image img = GenImageColor(W, H, BLANK);
    Color* px = (Color*)img.data;
    for (size_t i = 0; i < a.size(); i++)
        px[i] = Color{clampByte(col[i].r * 255), clampByte(col[i].g * 255), clampByte(col[i].b * 255), clampByte(a[i] * 255)};
    return img;
}

gfx::MatId decalMaterial(Decal kind, uint32_t variant) {
    std::string key = "#decal" + std::to_string((int)kind) + "|" + std::to_string(variant % 8);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    gfx::MaterialDesc d;
    Image di = decalImage(kind, variant % 8);
    dumpSign(di, "decal" + std::to_string((int)kind) + "_" + std::to_string(variant % 8));
    d.albedo = upload(di, false);
    d.transparent = true;
    d.castsShadow = false;
    d.roughness = kind == Decal::Poster ? 0.85f : kind == Decal::Graffiti ? 0.6f : 0.9f;
    d.uvScale = 1;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

void clearSignCache() { g_signCache.clear(); }

gfx::MatId crateLabelMaterial(const std::string& title, uint32_t seed) {
    std::string key = "crate|" + title + "|" + std::to_string(seed % 8);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Rng r(seed);
    Surface sf(256);
    genCrateWood(sf, seed);
    PbrImages pi = bake(sf, BakeOpts{});
    Image img = ImageCopy(pi.albedo);
    pi.unload();
    ImageResize(&img, 512, 256);
    // yellow hazard chevrons top/bottom
    for (int i = 0; i < 512; i += 32) {
        ImageDrawTriangle(&img, {(float)i, 0}, {(float)i - 10, 14}, {(float)i + 16, 0}, Color{200, 160, 40, 255});
        ImageDrawTriangle(&img, {(float)i + 16, 256}, {(float)i - 10, 242}, {(float)i, 256}, Color{200, 160, 40, 255});
    }
    ImageDrawRectangleLines(&img, {60, 60, 392, 130}, 4, Color{232, 226, 192, 255});
    drawTextFit(img, title, {70, 70, 372, 70}, 54, Color{232, 226, 192, 255}, true);
    char serial[96];
    snprintf(serial, sizeof serial, "%s · №%d", core::tr("ГРАЖДАНСКАЯ ОБОРОНА").c_str(), 1000 + (int)(r.f() * 8999));
    drawTextFit(img, serial, {70, 140, 372, 40}, 22, Color{232, 226, 192, 255}, true);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.04f;
    d.roughness = 0.75f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

static void gauge(Image& img, int cx, int cy, int rad, const char* label, float v) {
    ImageDrawCircle(&img, cx, cy, rad + 6, Color{26, 26, 26, 255});
    ImageDrawCircle(&img, cx, cy, rad, Color{234, 230, 212, 255});
    for (int i = 0; i <= 10; i++) {
        float a = PI * (0.75f + 1.5f * i / 10);
        ImageDrawLineEx(&img, {cx + cosf(a) * rad * 0.78f, cy + sinf(a) * rad * 0.78f}, {cx + cosf(a) * rad * 0.95f, cy + sinf(a) * rad * 0.95f}, 2, Color{34, 34, 34, 255});
    }
    float a = PI * (0.75f + 1.5f * v);
    ImageDrawLineEx(&img, {(float)cx, (float)cy}, {cx + cosf(a) * rad * 0.8f, cy + sinf(a) * rad * 0.8f}, 3, Color{192, 24, 24, 255});
    ImageDrawCircle(&img, cx, cy, 4, Color{34, 34, 34, 255});
    drawTextFit(img, label, {(float)cx - rad, cy + rad * 0.35f, rad * 2.0f, rad * 0.5f}, rad * 0.3f, Color{34, 34, 34, 255}, true);
}

static void weather(Image& img, uint32_t seed) {
    Rng r(seed);
    int w = img.width, h = img.height;
    for (int y = (int)(h * 0.7f); y < h; y++)
        for (int x = 0; x < w; x++) blend(img, x, y, Color{110, 55, 20, 255}, 0.5f * (y - h * 0.7f) / (h * 0.3f));
    for (int i = 0; i < 14; i++) {
        int x = (int)(r.f() * w), y0 = (int)(r.f() * h * 0.4f), l = 20 + (int)(r.f() * h * 0.5f);
        for (int y = 0; y < l; y++) blend(img, x, y0 + y, Color{20, 12, 6, 255}, 0.35f * (1 - (float)y / l));
    }
    speckle(img, w * h / 20, r, 0.06f, false);
}

gfx::MatId fvuPanelMaterial() {
    auto it = g_signCache.find("#fvu");
    if (it != g_signCache.end()) return it->second;
    Image img = GenImageColor(768, 576, Color{77, 95, 69, 255});
    ImageDrawRectangleLines(&img, {6, 6, 756, 564}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {210, 6}, {210, 430}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {6, 430}, {762, 430}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {540, 6}, {540, 430}, 4, Color{0, 0, 0, 140});
    for (int i = 0; i < 19; i++) ImageDrawRectangle(&img, 28, 34 + i * 20, 160, 9, Color{16, 22, 15, 255});
    gauge(img, 290, 86, 36, "ДАВЛ.", 0.55f);
    gauge(img, 384, 86, 36, "РАСХОД", 0.7f);
    gauge(img, 478, 86, 36, "РАЗРЯЖ.", 0.35f);
    ImageDrawCircle(&img, 384, 224, 74, Color{37, 42, 36, 255});
    ImageDrawCircleLines(&img, 384, 224, 74, Color{119, 119, 119, 255});
    ImageDrawCircle(&img, 650, 170, 72, Color{58, 74, 52, 255});
    ImageDrawRectangle(&img, 612, 162, 76, 16, Color{17, 17, 17, 255});
    const char* lb[3] = {"ВОЗДУХ", "ФИЛЬТР", "РЕЗЕРВ"};
    Color lc[3] = {{42, 154, 58, 255}, {216, 176, 32, 255}, {138, 26, 26, 255}};
    for (int i = 0; i < 3; i++) {
        int y = 290 + i * 46;
        drawTextFit(img, lb[i], {540, (float)y - 12, 130, 28}, 20, Color{216, 210, 176, 255}, true);
        ImageDrawCircle(&img, 700, y, 10, lc[i]);
    }
    drawTextFit(img, "ФВУ-100/50", {220, 460, 520, 90}, 70, Color{232, 226, 192, 255}, true);
    ImageDrawRectangle(&img, 30, 450, 150, 80, Color{184, 184, 176, 255});
    const char* pl[4] = {"ФИЛЬТРОВЕНТИЛЯЦИОННАЯ", "УСТАНОВКА · 100 М³/Ч", "№ 2218 · 1981 г.", "ГО СССР"};
    for (int i = 0; i < 4; i++) drawTextFit(img, pl[i], {34, 455.0f + i * 17, 142, 16}, 12, Color{34, 34, 34, 255}, false);
    for (int i = 0; i < 768; i += 40)
        ImageDrawTriangle(&img, {(float)i, 556}, {(float)i - 10, 576}, {(float)i + 30, 556}, ((i / 40) % 2) ? Color{216, 176, 32, 255} : Color{17, 17, 17, 255});
    weather(img, 77);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.15f;
    d.roughness = 0.55f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache["#fvu"] = id;
    return id;
}

gfx::MatId generatorPanelMaterial() {
    auto it = g_signCache.find("#gen");
    if (it != g_signCache.end()) return it->second;
    Image img = GenImageColor(512, 320, Color{63, 90, 60, 255});
    ImageDrawRectangleLines(&img, {5, 5, 502, 310}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {250, 5}, {250, 315}, 4, Color{0, 0, 0, 140});
    for (int i = 0; i < 11; i++) ImageDrawRectangle(&img, 28, 34 + i * 22, 196, 10, Color{20, 28, 22, 255});
    drawTextFit(img, "ДГ-16", {262, 50, 240, 60}, 46, Color{232, 226, 192, 255}, true);
    drawTextFit(img, "16 кВт · 230/400 В · 50 Гц", {262, 105, 240, 24}, 17, Color{232, 226, 192, 255}, true);
    ImageDrawRectangle(&img, 312, 140, 140, 74, Color{184, 184, 176, 255});
    const char* pl[4] = {"ДИЗЕЛЬ-ГЕНЕРАТОР", "№ 0471-83 · 1983 г.", "МАССА 410 КГ", "СДЕЛАНО В СССР"};
    for (int i = 0; i < 4; i++) drawTextFit(img, pl[i], {316, 146.0f + i * 15, 132, 14}, 11, Color{34, 34, 34, 255}, false);
    ImageDrawTriangle(&img, {330, 236}, {290, 300}, {370, 300}, Color{240, 192, 32, 255});
    gauge(img, 120, 280, 26, "V", 0.62f);
    weather(img, 91);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.15f;
    d.roughness = 0.55f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache["#gen"] = id;
    return id;
}

gfx::MatId blackboardMaterial(uint32_t seed) {
    std::string key = "#board" + std::to_string(seed % 4);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Rng r(seed);
    Image img = GenImageColor(512, 192, Color{31, 58, 44, 255});
    for (int i = 0; i < 40; i++) ImageDrawRectangle(&img, (int)(r.f() * 512), (int)(r.f() * 192), 60, 3, Color{255, 255, 255, 15});
    std::string t = core::tr("Гражданская оборона. Урок №") + std::to_string(3 + (int)(r.f() * 9));
    ImageDrawTextEx(&img, core::uiFont(false), t.c_str(), {24, 20}, 26, 0.5f, Color{230, 230, 220, 255});
    const char* lines[4] = {"Сигнал «Внимание всем!»:", "1. Надеть противогаз", "2. Закрыть окна и двери", "3. Спуститься в убежище"};
    for (int i = 0; i < 4; i++)
        ImageDrawTextEx(&img, core::uiFont(false), core::tr(lines[i]).c_str(), {28, 66.0f + i * 28}, 19, 0.4f, Color{230, 230, 220, 255});
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.02f;
    d.roughness = 0.9f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

gfx::MatId imageMaterial(const std::string& rel) {
    std::string key = "#img" + rel;
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Image img = LoadImage(core::assetPath(rel).c_str());
    if (!img.data) img = GenImageColor(4, 4, GRAY);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

}  // namespace tex
