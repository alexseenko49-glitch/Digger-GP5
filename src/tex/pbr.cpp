#include "tex/pbr.h"
#include <functional>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <thread>

namespace tex {

static thread_local bool t_inWorker = false;

int threadCount() {
    static int n = [] {
        unsigned h = std::thread::hardware_concurrency();
        if (const char* e = getenv("DIGGER_TEX_THREADS")) h = (unsigned)atoi(e);   // testing
        return (int)std::clamp(h ? h : 2u, 1u, 8u);
    }();
    return n;
}

void parallelFor(int count, const std::function<void(int)>& fn) {
    int nt = std::min(threadCount(), count);
    if (nt <= 1 || t_inWorker) {
        for (int i = 0; i < count; i++) fn(i);
        return;
    }
    std::atomic<int> next{0};
    auto work = [&]() {
        t_inWorker = true;
        for (int i; (i = next.fetch_add(1)) < count;) fn(i);
        t_inWorker = false;
    };
    std::vector<std::thread> th;
    th.reserve(nt - 1);
    for (int t = 1; t < nt; t++) th.emplace_back(work);
    work();
    for (auto& t : th) t.join();
}

void PbrImages::unload() {
    if (albedo.data) UnloadImage(albedo);
    if (normal.data) UnloadImage(normal);
    if (orm.data) UnloadImage(orm);
    albedo = normal = orm = Image{};
}

Surface::Surface(int size) : n(size) {
    size_t N = (size_t)n * n;
    r.assign(N, 0.8f); g.assign(N, 0.8f); b.assign(N, 0.8f);
    a.assign(N, 1.0f); h.assign(N, 0.5f);
    rough.assign(N, 0.8f); metal.assign(N, 0.0f); ao.assign(N, 1.0f);
}

void Surface::each(const std::function<void(int, int, int, float, float)>& fn) {
    const float inv = 1.0f / n;
    // chunks of rows to amortise scheduling
    int chunk = std::max(1, n / 64);
    int chunks = (n + chunk - 1) / chunk;
    parallelFor(chunks, [&](int c) {
        int y0 = c * chunk, y1 = std::min(n, y0 + chunk);
        for (int y = y0; y < y1; y++) {
            float v = (y + 0.5f) * inv;
            int row = y * n;
            for (int x = 0; x < n; x++) fn(x, y, row + x, (x + 0.5f) * inv, v);
        }
    });
}

float Field::at(float u, float w) const {
    float x = u * n - 0.5f, y = w * n - 0.5f;
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    int x0 = wrapi(xi, n), x1 = wrapi(xi + 1, n), y0 = wrapi(yi, n), y1 = wrapi(yi + 1, n);
    float a = v[y0 * n + x0], b = v[y0 * n + x1], c = v[y1 * n + x0], d = v[y1 * n + x1];
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

Field lowField(int n, const std::function<float(float, float)>& f) {
    Field F;
    F.n = std::max(4, n);
    F.v.resize((size_t)F.n * F.n);
    float inv = 1.0f / F.n;
    parallelFor(F.n, [&](int y) {
        for (int x = 0; x < F.n; x++) F.v[y * F.n + x] = f((x + 0.5f) * inv, (y + 0.5f) * inv);
    });
    return F;
}

// separable wrapped box blur (two passes ~ tent)
static void boxBlur(const std::vector<float>& src, std::vector<float>& dst, int n, int rad) {
    std::vector<float> tmp(src.size());
    float k = 1.0f / (2 * rad + 1);
    parallelFor(n, [&](int y) {
        const float* s = &src[(size_t)y * n];
        float acc = 0;
        for (int i = -rad; i <= rad; i++) acc += s[wrapi(i, n)];
        for (int x = 0; x < n; x++) {
            tmp[(size_t)y * n + x] = acc * k;
            acc += s[wrapi(x + rad + 1, n)] - s[wrapi(x - rad, n)];
        }
    });
    dst.resize(src.size());
    parallelFor(n, [&](int x) {
        float acc = 0;
        for (int i = -rad; i <= rad; i++) acc += tmp[(size_t)wrapi(i, n) * n + x];
        for (int y = 0; y < n; y++) {
            dst[(size_t)y * n + x] = acc * k;
            acc += tmp[(size_t)wrapi(y + rad + 1, n) * n + x] - tmp[(size_t)wrapi(y - rad, n) * n + x];
        }
    });
}

PbrImages bake(Surface& s, const BakeOpts& o) {
    const int n = s.n;
    const size_t N = (size_t)n * n;
    PbrImages out;
    auto mk = [&]() {
        Image im{};
        im.data = RL_MALLOC(N * 4);
        im.width = n;
        im.height = n;
        im.mipmaps = 1;
        im.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        return im;
    };
    out.albedo = mk();
    out.normal = mk();
    out.orm = mk();
    // cavity AO from blurred height
    std::vector<float> blur;
    if (o.cavityAO > 0) {
        int rad = std::max(1, o.cavityRadius * n / 512);
        boxBlur(s.h, blur, n, rad);
        std::vector<float> b2;
        boxBlur(blur, b2, n, rad);
        blur.swap(b2);
    }
    const float str = o.normalStrength * n / 512.0f * 0.5f;
    unsigned char* A = (unsigned char*)out.albedo.data;
    unsigned char* Nm = (unsigned char*)out.normal.data;
    unsigned char* O = (unsigned char*)out.orm.data;
    parallelFor(n, [&](int y) {
        int ym = wrapi(y - 1, n), yp = wrapi(y + 1, n);
        for (int x = 0; x < n; x++) {
            int xm = wrapi(x - 1, n), xp = wrapi(x + 1, n);
            auto H = [&](int xx, int yy) { return s.h[(size_t)yy * n + xx]; };
            // Sobel
            float dx = (H(xp, ym) + 2 * H(xp, y) + H(xp, yp)) - (H(xm, ym) + 2 * H(xm, y) + H(xm, yp));
            float dy = (H(xm, yp) + 2 * H(x, yp) + H(xp, yp)) - (H(xm, ym) + 2 * H(x, ym) + H(xp, ym));
            dx *= str * 0.25f;
            dy *= str * 0.25f;
            // frame: T = +u (image right), B = +v (image down: row 0 is uploaded at v = 0),
            // i.e. B = dP/dv as a derivative-based TBN computes it.
            float nx = -dx, ny = -dy, nz = 1.0f;
            float il = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
            size_t i = (size_t)y * n + x;
            float cav = 1.0f;
            if (!blur.empty()) cav = 1.0f - clamp01((blur[i] - s.h[i]) * 5.0f) * o.cavityAO;
            float ao = clamp01(s.ao[i] * cav);
            float ak = 1.0f - (1.0f - cav) * o.albedoCavity;
            A[i * 4 + 0] = clampByte(s.r[i] * ak * 255.0f + 0.5f);
            A[i * 4 + 1] = clampByte(s.g[i] * ak * 255.0f + 0.5f);
            A[i * 4 + 2] = clampByte(s.b[i] * ak * 255.0f + 0.5f);
            A[i * 4 + 3] = clampByte(s.a[i] * 255.0f + 0.5f);
            Nm[i * 4 + 0] = clampByte((nx * il * 0.5f + 0.5f) * 255.0f + 0.5f);
            Nm[i * 4 + 1] = clampByte((ny * il * 0.5f + 0.5f) * 255.0f + 0.5f);
            Nm[i * 4 + 2] = clampByte((nz * il * 0.5f + 0.5f) * 255.0f + 0.5f);
            Nm[i * 4 + 3] = clampByte(s.h[i] * 255.0f + 0.5f);
            O[i * 4 + 0] = clampByte(ao * 255.0f + 0.5f);
            O[i * 4 + 1] = clampByte(clamp01(s.rough[i]) * 255.0f + 0.5f);
            O[i * 4 + 2] = clampByte(clamp01(s.metal[i]) * 255.0f + 0.5f);
            O[i * 4 + 3] = 255;
        }
    });
    return out;
}

void crackLine(std::vector<float>& mask, int n, Rng& r, float x, float y, float ang, int steps, float width,
               float stepPx, float wander, int branchDepth) {
    // Directional, jagged crack: the heading wanders but is pulled back to the base angle,
    // so cracks run across the surface instead of curling up.
    const float base = ang;
    stepPx = std::min(stepPx, 1.0f);
    for (int k = 0; k < steps; k++) {
        float t = (float)k / steps;
        float w = width * (1.0f - 0.6f * t) + 0.35f;
        int rad = (int)ceilf(w + 1);
        for (int j = -rad; j <= rad; j++)
            for (int i = -rad; i <= rad; i++) {
                float fx = (x - floorf(x)) - 0.5f, fy = (y - floorf(y)) - 0.5f;
                float d = sqrtf((i - fx) * (i - fx) + (j - fy) * (j - fy));
                float m = clamp01(w + 0.5f - d);
                if (m <= 0) continue;
                float& M = mask[(size_t)wrapi((int)floorf(y) + j, n) * n + wrapi((int)floorf(x) + i, n)];
                M = std::max(M, m * (1.0f - 0.4f * t));
            }
        ang += r.range(-wander, wander) * 0.5f + (base - ang) * 0.04f;
        if (r.chance(0.04f)) ang += r.range(-0.7f, 0.7f);   // sharp kink
        x += cosf(ang) * stepPx;
        y += sinf(ang) * stepPx;
        if (branchDepth > 0 && r.chance(0.012f))
            crackLine(mask, n, r, x, y, ang + r.range(0.5f, 1.1f) * (r.chance(0.5f) ? 1 : -1), (int)(steps * (1 - t) * 0.5f),
                      w * 0.6f, stepPx, wander, branchDepth - 1);
    }
}

void applyCracks(Surface& s, const std::vector<float>& mask, float depth, float darken, C3 inner) {
    s.each([&](int, int, int i, float, float) {
        float m = mask[i];
        if (m <= 0) return;
        s.h[i] -= depth * m;
        s.mixAlbedo(i, s.r[i] * inner.r, s.g[i] * inner.g, s.b[i] * inner.b, darken * m);
        s.rough[i] = lerpf(s.rough[i], 0.95f, m);
        s.ao[i] *= 1.0f - 0.6f * m;
    });
}

void streaks(Surface& s, Rng& r, int count, float len, float strength, C3 col, float roughDelta, float y0, float y1) {
    const int n = s.n;
    for (int c = 0; c < count; c++) {
        int x = (int)(r.f() * n), ys = (int)(r.range(y0, y1) * n);
        int L = (int)(len * n * r.range(0.4f, 1.0f));
        float wid = r.range(1.0f, 4.0f) * n / 512.0f;
        float st = strength * r.range(0.4f, 1.0f);
        float drift = 0;
        for (int k = 0; k < L; k++) {
            float t = (float)k / L;
            float a = st * (1 - t) * (0.6f + 0.4f * sinf(k * 0.07f + c));
            drift += r.range(-0.15f, 0.15f);
            int wr = (int)ceilf(wid);
            for (int i = -wr; i <= wr; i++) {
                float m = clamp01(1 - fabsf((float)i) / (wid + 0.5f));
                int idx = s.idx(x + i + (int)drift, ys + k);
                s.mixAlbedo(idx, col.r, col.g, col.b, a * m);
                s.rough[idx] = clamp01(s.rough[idx] + roughDelta * a * m);
            }
        }
    }
}

}  // namespace tex
