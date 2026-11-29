// tex/tex_common.h — internal helpers shared by the texture generator files.
#pragma once
#include "tex/noise.h"
#include "raylib.h"
#include <algorithm>
#include <cmath>

namespace tex::detail {

inline Color* px(Image& img) { return (Color*)img.data; }
inline Image blank(int w, int h, Color c) { return GenImageColor(w, h, c); }
inline void put(Image& img, int x, int y, Color c) {
    x = ((x % img.width) + img.width) % img.width;
    y = ((y % img.height) + img.height) % img.height;
    px(img)[y * img.width + x] = c;
}
inline Color get(Image& img, int x, int y) {
    x = ((x % img.width) + img.width) % img.width;
    y = ((y % img.height) + img.height) % img.height;
    return px(img)[y * img.width + x];
}
inline void blend(Image& img, int x, int y, Color c, float a) { put(img, x, y, lerpColor(get(img, x, y), c, a)); }
// filled rect with wrap-around
inline void rect(Image& img, int x, int y, int w, int h, Color c, float a = 1.0f) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) blend(img, x + i, y + j, c, a);
}
inline void ellipse(Image& img, float cx, float cy, float rx, float ry, Color c, float a) {
    for (int y = (int)(cy - ry); y <= (int)(cy + ry); y++)
        for (int x = (int)(cx - rx); x <= (int)(cx + rx); x++) {
            float dx = (x - cx) / rx, dy = (y - cy) / ry, d = dx * dx + dy * dy;
            if (d <= 1) blend(img, x, y, c, a * (1 - d * d));
        }
}
// multiply every pixel by (1 + amp*(fbm-0.5)) — breaks up flat colour
inline void modulate(Image& img, float scale, float amp, uint32_t seed, int oct = 4) {
    int period = (int)scale;
    for (int y = 0; y < img.height; y++)
        for (int x = 0; x < img.width; x++) {
            float n = fbm(x * scale / img.width, y * scale / img.height, period, oct, seed);
            Color& c = px(img)[y * img.width + x];
            float k = 1 + amp * (n - 0.5f) * 2;
            c = Color{clampByte(c.r * k), clampByte(c.g * k), clampByte(c.b * k), c.a};
        }
}
inline void speckle(Image& img, int count, Rng& r, float alpha, bool light) {
    for (int i = 0; i < count; i++) {
        int x = (int)(r.f() * img.width), y = (int)(r.f() * img.height);
        blend(img, x, y, light ? WHITE : BLACK, alpha * r.f());
    }
}

}  // namespace tex::detail
