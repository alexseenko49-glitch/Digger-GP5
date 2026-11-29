#include "models/detail.h"
#include "raymath.h"
#include <algorithm>

namespace models::detail {

gfx::MatId xmat(XMat m) {
    static gfx::MatId ids[(int)XMat::Count] = {};
    const float marker = 1.0f + 0.000173f * ((int)m + 1);   // identifies our entries in the registry
    gfx::MatId& id = ids[(int)m];
    if (id && id < gfx::materialCount() && gfx::material(id).uvScale == marker) return id;
    gfx::MaterialDesc d;
    d.uvScale = marker;
    switch (m) {
        case XMat::GlassDark:
        case XMat::GlassLit:
            d.roughness = 0.06f; d.specular = 0.5f; d.shininess = 120;
            if (m == XMat::GlassLit) d.nightEmissive = 1.0f;
            break;
        case XMat::Chrome: d.roughness = 0.22f; d.metallic = 1.0f; d.specular = 0.8f; d.shininess = 90; break;
        case XMat::Rubber: d.roughness = 0.88f; d.specular = 0.03f; d.shininess = 6; break;
        case XMat::Skin: d.roughness = 0.62f; d.specular = 0.05f; d.shininess = 10; break;
        case XMat::Ceramic: d.roughness = 0.12f; d.specular = 0.4f; d.shininess = 80; break;
        case XMat::Lamp: d.emissive = 1.6f; d.castsShadow = false; d.roughness = 0.2f; break;
        default: break;
    }
    id = gfx::addMaterial(d);
    return id;
}

void cylX(MeshBuilder& mb, Vector3 c, float r, float len, Color col, int seg, bool caps) {
    mb.push(); mb.translate(c.x, c.y, c.z); mb.rotateZ(kPi / 2);
    mb.cylinder({0, 0, 0}, r, r, len, col, seg, caps);
    mb.pop();
}
void cylZ(MeshBuilder& mb, Vector3 c, float r, float len, Color col, int seg, bool caps) {
    mb.push(); mb.translate(c.x, c.y, c.z); mb.rotateX(kPi / 2);
    mb.cylinder({0, 0, 0}, r, r, len, col, seg, caps);
    mb.pop();
}

std::vector<Vector2> roundRect(float w, float h, float r, int n) {
    r = std::min(r, std::min(w, h) * 0.5f);
    std::vector<Vector2> p;
    const Vector2 cs[4] = {{w / 2 - r, -h / 2 + r}, {w / 2 - r, h / 2 - r}, {-w / 2 + r, h / 2 - r}, {-w / 2 + r, -h / 2 + r}};
    for (int c = 0; c < 4; c++) {
        float a0 = -kPi / 2 + c * kPi / 2;
        if (r <= 1e-5f) { p.push_back(cs[c]); continue; }
        for (int i = 0; i <= n; i++) {
            float a = a0 + (kPi / 2) * i / n;
            p.push_back({cs[c].x + cosf(a) * r, cs[c].y + sinf(a) * r});
        }
    }
    return p;
}

void latheX(MeshBuilder& mb, Vector3 c, const std::vector<Vector2>& prof, Color col, int seg, float crease) {
    // local Y -> world +X : rotateZ(-90°)
    mb.push(); mb.translate(c.x, c.y, c.z); mb.rotateZ(-kPi / 2);
    mb.lathe(prof, col, seg, crease);
    mb.pop();
}
void latheZ(MeshBuilder& mb, Vector3 c, const std::vector<Vector2>& prof, Color col, int seg, float crease) {
    // local Y -> world +Z : rotateX(+90°)
    mb.push(); mb.translate(c.x, c.y, c.z); mb.rotateX(kPi / 2);
    mb.lathe(prof, col, seg, crease);
    mb.pop();
}

void rod(MeshBuilder& mb, Vector3 a, Vector3 b, float s, Color col) {
    Vector3 d = Vector3Subtract(b, a);
    float len = Vector3Length(d);
    if (len < 1e-5f) return;
    Vector3 dir = Vector3Scale(d, 1 / len);
    mb.push();
    mb.translate((a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2);
    // yaw then pitch so that local +Z maps to dir
    float yaw = atan2f(dir.x, dir.z), pitch = asinf(std::clamp(-dir.y, -1.0f, 1.0f));
    mb.rotateY(yaw);
    mb.rotateX(pitch);
    mb.box({0, 0, 0}, {s, s, len}, col);
    mb.pop();
}

static float smoothNoise(Vector3 d, unsigned seed) {
    Rng r(seed);
    float v = 0;
    for (int o = 0; o < 4; o++) {
        Vector3 k = {r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)};
        float f = 2.0f + o * 1.7f;
        v += sinf((d.x * k.x + d.y * k.y + d.z * k.z) * f + r.range(0, 6.28f)) / (1 + o * 0.6f);
    }
    return v * 0.45f;
}

void blob(MeshBuilder& mb, Vector3 c, Vector3 rad, Color col, unsigned seed, int rings, int seg, float noise) {
    std::vector<std::vector<Vector3>> g(rings + 1, std::vector<Vector3>(seg));
    std::vector<std::vector<Color>> cg(rings + 1, std::vector<Color>(seg));
    Rng r(seed);
    float tw = r.range(0, 6.28f);
    for (int i = 0; i <= rings; i++) {
        float th = kPi * (1.0f - (float)i / rings);   // bottom -> top
        for (int j = 0; j < seg; j++) {
            float ph = tw + 2 * kPi * j / seg;
            Vector3 d = {sinf(th) * sinf(ph), cosf(th), sinf(th) * cosf(ph)};
            float k = 1 + noise * smoothNoise(d, seed);
            if (i == 0 || i == rings) k = 1 + noise * 0.3f * smoothNoise({0, d.y, 0}, seed);
            g[i][j] = {c.x + d.x * rad.x * k, c.y + d.y * rad.y * k, c.z + d.z * rad.z * k};
            // darker underneath / inside, lighter on top
            float sh = 0.62f + 0.38f * (d.y * 0.5f + 0.5f) + 0.08f * smoothNoise(d, seed + 7);
            cg[i][j] = shade(col, sh);
        }
    }
    mb.surface(g, cg, true, 80);
}

}  // namespace models::detail
