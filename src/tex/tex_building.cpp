// Building surfaces: grain, brick, concrete, plaster, panel facade, roof.
#include "tex/texgen.h"
#include "tex/tex_common.h"

namespace tex {
using namespace detail;

Image grain(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{216, 216, 216, 255});
    for (int i = 0; i < n * n / 10; i++) {
        unsigned char v = (unsigned char)(150 + r.f() * 105);
        rect(img, (int)(r.f() * n), (int)(r.f() * n), 1 + (int)(r.f() * 2), 1 + (int)(r.f() * 2), Color{v, v, v, 255}, 0.6f);
    }
    for (int i = 0; i < 40; i++) ellipse(img, r.f() * n, r.f() * n, 10 + r.f() * 30, 6 + r.f() * 20, BLACK, 0.03f + r.f() * 0.05f);
    // hairline cracks
    for (int i = 0; i < 6; i++) {
        float x = r.f() * n, y = r.f() * n;
        for (int k = 0; k < 60; k++) {
            blend(img, (int)x, (int)y, BLACK, 0.28f);
            x += r.f() * 2 - 1;
            y += r.f() * 2 - 0.4f;
        }
    }
    modulate(img, 4, 0.06f, seed + 7);
    return img;
}

Image brick(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{170, 160, 150, 255});   // mortar
    int rows = 8, cols = 4;
    int bh = n / rows, bw = n / cols;
    for (int row = 0; row < rows; row++) {
        int off = (row % 2) * bw / 2;
        for (int c = 0; c < cols + 1; c++) {
            Color base = Color{(unsigned char)(150 + r.f() * 40), (unsigned char)(70 + r.f() * 25), (unsigned char)(50 + r.f() * 20), 255};
            int x0 = c * bw + off, y0 = row * bh;
            for (int y = 2; y < bh - 1; y++)
                for (int x = 2; x < bw - 1; x++) {
                    float k = 0.85f + 0.3f * fbm((x0 + x) * 8.0f / n, (y0 + y) * 8.0f / n, 8, 3, seed);
                    put(img, x0 + x, y0 + y, scaleColor(base, k));
                }
        }
    }
    speckle(img, n * n / 12, r, 0.15f, false);
    return img;
}

Image concrete(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{200, 198, 192, 255});
    modulate(img, 8, 0.12f, seed, 5);
    speckle(img, n * n / 6, r, 0.12f, r.f() < 0.5f);
    speckle(img, n * n / 8, r, 0.1f, true);
    // formwork seams
    for (int x = 0; x < n; x++) { blend(img, x, n / 2, BLACK, 0.12f); blend(img, x, 0, BLACK, 0.18f); }
    for (int i = 0; i < 18; i++) ellipse(img, r.f() * n, r.f() * n, 4 + r.f() * 20, 3 + r.f() * 12, Color{90, 80, 60, 255}, 0.08f);
    return img;
}

Image plaster(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{232, 228, 218, 255});
    modulate(img, 6, 0.08f, seed, 5);
    speckle(img, n * n / 5, r, 0.07f, false);
    // damp stains near the bottom
    for (int y = n * 3 / 4; y < n; y++)
        for (int x = 0; x < n; x++) {
            float k = (y - n * 0.75f) / (n * 0.25f) * fbm(x * 6.0f / n, y * 6.0f / n, 6, 3, seed + 3);
            blend(img, x, y, Color{120, 100, 70, 255}, k * 0.35f);
        }
    return img;
}

Image panelFacade(int n, uint32_t seed) {
    // 4 bays x 4 floors of a soviet panel block; alpha = lit-window mask
    Rng r(seed);
    Image img = blank(n, n, Color{226, 220, 206, 0});
    modulate(img, 8, 0.06f, seed, 4);
    int cw = n / 4, ch = n / 4;
    for (int fy = 0; fy < 4; fy++)
        for (int bx = 0; bx < 4; bx++) {
            int x0 = bx * cw, y0 = fy * ch;
            // panel seams
            for (int i = 0; i < cw; i++) blend(img, x0 + i, y0, Color{80, 70, 60, 0}, 0.4f);
            for (int j = 0; j < ch; j++) blend(img, x0, y0 + j, Color{80, 70, 60, 0}, 0.4f);
            // window
            int wx = x0 + cw * 22 / 128, wy = y0 + ch * 18 / 128, ww = cw * 84 / 128, wh = ch * 64 / 128;
            rect(img, wx - 3, wy - 3, ww + 6, wh + 6, Color{244, 241, 234, 0});
            bool lit = r.f() < 0.45f;
            Color warm = r.f() < 0.5f ? Color{255, 214, 150, 255} : Color{255, 236, 190, 255};
            for (int y = 0; y < wh; y++)
                for (int x = 0; x < ww; x++) {
                    float t = (float)y / wh;
                    Color g = lerpColor(Color{157, 180, 201, 0}, Color{47, 67, 88, 0}, t);
                    if (lit) g = lerpColor(g, warm, 0.25f);
                    // curtain on the left third
                    if (x < ww / 3) g = lerpColor(g, Color{205, 170, 120, 0}, 0.55f);
                    // reflection
                    if (x + y < ww / 2) g = lerpColor(g, WHITE, 0.15f);
                    g.a = lit ? 255 : 0;
                    put(img, wx + x, wy + y, g);
                }
            // frame mullions
            rect(img, wx + ww / 2 - 2, wy, 4, wh, Color{244, 241, 234, 0});
            rect(img, wx, wy + wh * 4 / 10, ww, 3, Color{244, 241, 234, 0});
            // sill + shadow below
            rect(img, wx - 4, wy + wh + 3, ww + 8, 5, Color{140, 132, 120, 0});
            rect(img, wx - 4, wy + wh + 8, ww + 8, 10, Color{60, 50, 40, 0}, 0.2f);
        }
    return img;
}

Image roof(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{70, 68, 64, 255});
    modulate(img, 8, 0.15f, seed, 4);
    speckle(img, n * n / 4, r, 0.2f, r.f() < 0.5f);
    for (int i = 0; i < n; i += n / 4)
        for (int x = 0; x < n; x++) blend(img, x, i, BLACK, 0.25f);
    return img;
}

}  // namespace tex
