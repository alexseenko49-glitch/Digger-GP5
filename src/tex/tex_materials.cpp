// Wood, metal, fabric, foliage and the civil-defence crate boards.
#include "tex/texgen.h"
#include "tex/tex_common.h"

namespace tex {
using namespace detail;

Image wood(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{200, 170, 130, 255});
    int planks = 4, pw = n / planks;
    for (int p = 0; p < planks; p++) {
        float shade = 0.85f + r.f() * 0.25f, ph = r.f() * 10;
        for (int y = 0; y < n; y++)
            for (int x = 0; x < pw; x++) {
                float g = sinf((x + fbm(x * 4.0f / n, y * 2.0f / n, 0, 3, seed + p) * 30) * 0.5f + ph) * 0.5f + 0.5f;
                Color c = lerpColor(Color{190, 150, 105, 255}, Color{150, 110, 70, 255}, g * 0.6f);
                put(img, p * pw + x, y, scaleColor(c, shade));
            }
        for (int y = 0; y < n; y++) put(img, p * pw, y, Color{90, 60, 35, 255});
    }
    for (int i = 0; i < 6; i++) ellipse(img, r.f() * n, r.f() * n, 3 + r.f() * 4, 6 + r.f() * 8, Color{100, 65, 35, 255}, 0.6f);
    return img;
}

Image parquet(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{170, 120, 75, 255});
    int k = 8, s = n / k;
    for (int j = 0; j < k; j++)
        for (int i = 0; i < k; i++) {
            bool hor = ((i / 2 + j / 2) & 1) == 0;
            float shade = 0.85f + r.f() * 0.3f;
            for (int y = 0; y < s; y++)
                for (int x = 0; x < s; x++) {
                    float g = sinf((hor ? y : x) * 1.3f + fbm(x * 3.0f / s, y * 3.0f / s, 0, 2, seed + i * 7 + j) * 6) * 0.5f + 0.5f;
                    Color c = lerpColor(Color{180, 125, 75, 255}, Color{135, 90, 50, 255}, g * 0.5f);
                    put(img, i * s + x, j * s + y, scaleColor(c, shade));
                }
            rect(img, i * s, j * s, s, 1, Color{70, 45, 25, 255}, 0.6f);
            rect(img, i * s, j * s, 1, s, Color{70, 45, 25, 255}, 0.6f);
        }
    return img;
}

Image rustMetal(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{120, 120, 118, 255});
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float v = fbm(x * 8.0f / n, y * 8.0f / n, 8, 5, seed);
            float rust = std::max(0.0f, (v - 0.45f) * 3.0f);
            Color base = scaleColor(Color{125, 125, 122, 255}, 0.85f + v * 0.3f);
            put(img, x, y, lerpColor(base, Color{140, 70, 30, 255}, std::min(1.0f, rust)));
        }
    // streaks
    for (int i = 0; i < 20; i++) {
        int x = (int)(r.f() * n), y0 = (int)(r.f() * n / 2), l = 20 + (int)(r.f() * n / 2);
        for (int y = 0; y < l; y++) blend(img, x, y0 + y, Color{90, 45, 20, 255}, 0.35f * (1 - (float)y / l));
    }
    return img;
}

Image paintedMetal(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{235, 235, 230, 255});
    modulate(img, 6, 0.06f, seed, 4);
    // chipped paint exposing rust
    for (int i = 0; i < 30; i++) ellipse(img, r.f() * n, r.f() * n, 1 + r.f() * 5, 1 + r.f() * 4, Color{120, 70, 40, 255}, 0.7f);
    // bottom weathering (original "wthr")
    for (int y = n * 7 / 10; y < n; y++)
        for (int x = 0; x < n; x++) blend(img, x, y, Color{110, 55, 20, 255}, 0.5f * (y - n * 0.7f) / (n * 0.3f));
    for (int i = 0; i < 14; i++) {
        int x = (int)(r.f() * n), y0 = (int)(r.f() * n * 0.4f), l = 20 + (int)(r.f() * n * 0.5f);
        for (int y = 0; y < l; y++) blend(img, x, y0 + y, Color{20, 12, 6, 255}, 0.35f * (1 - (float)y / l));
    }
    speckle(img, n * n / 6, r, 0.06f, r.f() < 0.5f);
    return img;
}

Image crateWood(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{85, 96, 60, 255});
    for (int i = 0; i < 4; i++) rect(img, 0, i * n / 4 - 1, n, 3, BLACK, 0.35f);
    for (int i = 0; i < 260; i++) {
        int y = (int)(r.f() * n), x = (int)(r.f() * n), l = 40 + (int)(r.f() * 120);
        Color c = r.f() < 0.5f ? BLACK : Color{255, 240, 200, 255};
        for (int k = 0; k < l; k++) blend(img, x + k, y, c, r.f() < 0.5f ? 0.12f : 0.07f);
    }
    for (int i = 0; i < 40; i++) ellipse(img, r.f() * n, r.f() * n, 4 + r.f() * 16, 2 + r.f() * 5, Color{138, 106, 58, 255}, 0.15f + r.f() * 0.3f);
    return img;
}

Image fabric(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{220, 220, 220, 255});
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float w = ((x / 2 + y / 2) & 1) ? 0.92f : 1.0f;
            put(img, x, y, scaleColor(get(img, x, y), w));
        }
    modulate(img, 4, 0.1f, seed, 3);
    speckle(img, n * n / 10, r, 0.1f, false);
    return img;
}

Image foliage(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{90, 130, 60, 255});
    for (int i = 0; i < 700; i++) {
        float x = r.f() * n, y = r.f() * n;
        Color c = r.f() < 0.4f ? Color{60, 95, 40, 255} : r.f() < 0.5f ? Color{120, 160, 80, 255} : Color{80, 115, 50, 255};
        ellipse(img, x, y, 3 + r.f() * 4, 2 + r.f() * 3, c, 0.8f);
    }
    return img;
}

Image normalFromHeight(const Image& hIn, float strength) {
    Image h = ImageCopy(hIn);
    ImageFormat(&h, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image out = GenImageColor(h.width, h.height, Color{128, 128, 255, 255});
    auto L = [&](int x, int y) {
        Color c = get(h, x, y);
        return (c.r + c.g + c.b) / (3.0f * 255.0f);
    };
    for (int y = 0; y < h.height; y++)
        for (int x = 0; x < h.width; x++) {
            float dx = (L(x + 1, y) - L(x - 1, y)) * strength, dy = (L(x, y + 1) - L(x, y - 1)) * strength;
            float nz = 1.0f / sqrtf(dx * dx + dy * dy + 1);
            put(out, x, y, Color{clampByte((-dx * nz * 0.5f + 0.5f) * 255), clampByte((-dy * nz * 0.5f + 0.5f) * 255), clampByte((nz * 0.5f + 0.5f) * 255), 255});
        }
    UnloadImage(h);
    return out;
}

}  // namespace tex
