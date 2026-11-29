// Ground surfaces: asphalt, sidewalk slabs, grass, dirt, floor tiles, wall tiles, water.
#include "tex/texgen.h"
#include "tex/tex_common.h"

namespace tex {
using namespace detail;

Image asphalt(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{78, 78, 80, 255});
    modulate(img, 8, 0.18f, seed, 5);
    speckle(img, n * n / 3, r, 0.25f, true);
    speckle(img, n * n / 3, r, 0.3f, false);
    // patches & cracks
    for (int i = 0; i < 4; i++) ellipse(img, r.f() * n, r.f() * n, 15 + r.f() * 30, 10 + r.f() * 20, Color{50, 50, 52, 255}, 0.4f);
    for (int i = 0; i < 5; i++) {
        float x = r.f() * n, y = r.f() * n, a = r.f() * 6.28f;
        for (int k = 0; k < 80; k++) {
            blend(img, (int)x, (int)y, Color{30, 30, 30, 255}, 0.5f);
            a += r.range(-0.5f, 0.5f);
            x += cosf(a); y += sinf(a);
        }
    }
    return img;
}

Image sidewalk(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{170, 170, 166, 255});
    int k = 4, s = n / k;
    for (int j = 0; j < k; j++)
        for (int i = 0; i < k; i++) {
            float shade = 0.88f + r.f() * 0.2f;
            for (int y = 1; y < s - 1; y++)
                for (int x = 1; x < s - 1; x++) {
                    Color c = get(img, i * s + x, j * s + y);
                    put(img, i * s + x, j * s + y, scaleColor(c, shade));
                }
            for (int t = 0; t < s; t++) { put(img, i * s + t, j * s, Color{95, 95, 92, 255}); put(img, i * s, j * s + t, Color{95, 95, 92, 255}); }
        }
    modulate(img, 8, 0.1f, seed, 4);
    speckle(img, n * n / 5, r, 0.15f, false);
    return img;
}

Image grass(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{86, 112, 64, 255});
    modulate(img, 6, 0.22f, seed, 5);
    for (int i = 0; i < n * n / 2; i++) {
        int x = (int)(r.f() * n), y = (int)(r.f() * n);
        Color c = r.f() < 0.5f ? Color{120, 150, 80, 255} : Color{55, 80, 40, 255};
        blend(img, x, y, c, 0.5f);
        blend(img, x, y - 1, c, 0.3f);
    }
    for (int i = 0; i < 10; i++) ellipse(img, r.f() * n, r.f() * n, 8 + r.f() * 18, 6 + r.f() * 12, Color{110, 95, 60, 255}, 0.25f);
    return img;
}

Image dirt(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{120, 96, 70, 255});
    modulate(img, 8, 0.25f, seed, 5);
    speckle(img, n * n / 3, r, 0.25f, r.f() < 0.5f);
    for (int i = 0; i < 40; i++) ellipse(img, r.f() * n, r.f() * n, 1 + r.f() * 3, 1 + r.f() * 3, Color{150, 140, 125, 255}, 0.8f);
    return img;
}

Image floorTiles(int n, uint32_t seed, Color a, Color b) {
    Rng r(seed);
    Image img = blank(n, n, a);
    int k = 4, s = n / k;
    for (int j = 0; j < k; j++)
        for (int i = 0; i < k; i++) {
            Color c = ((i + j) & 1) ? b : a;
            c = scaleColor(c, 0.94f + r.f() * 0.1f);
            rect(img, i * s, j * s, s, s, c);
            rect(img, i * s, j * s, s, 2, Color{40, 40, 40, 255}, 0.5f);
            rect(img, i * s, j * s, 2, s, Color{40, 40, 40, 255}, 0.5f);
        }
    modulate(img, 6, 0.08f, seed, 4);
    speckle(img, n * n / 10, r, 0.1f, false);
    return img;
}

Image wallTiles(int n, uint32_t seed) {
    Rng r(seed);
    Image img = blank(n, n, Color{235, 238, 236, 255});
    int k = 8, s = n / k;
    for (int j = 0; j < k; j++)
        for (int i = 0; i < k; i++) {
            float shade = 0.95f + r.f() * 0.07f;
            rect(img, i * s, j * s, s, s, scaleColor(Color{235, 238, 236, 255}, shade));
            rect(img, i * s, j * s, s, 1, Color{150, 150, 145, 255});
            rect(img, i * s, j * s, 1, s, Color{150, 150, 145, 255});
        }
    speckle(img, n * n / 12, r, 0.12f, false);
    return img;
}

Image water(int n, uint32_t seed) {
    Image img = blank(n, n, Color{60, 100, 130, 200});
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float v = fbm(x * 6.0f / n, y * 6.0f / n, 6, 4, seed);
            put(img, x, y, Color{clampByte(50 + v * 60), clampByte(90 + v * 70), clampByte(120 + v * 70), 200});
        }
    return img;
}

}  // namespace tex
