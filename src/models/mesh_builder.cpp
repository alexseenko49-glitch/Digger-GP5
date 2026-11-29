#include "models/mesh_builder.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace models {

static constexpr float PI_F = 3.14159265f;

MeshBuilder::MeshBuilder() : cur_(MatrixIdentity()), nrm_(MatrixIdentity()) {
    bounds_ = {{0, 0, 0}, {0, 0, 0}};
}

void MeshBuilder::push() { stack_.push_back(cur_); }
void MeshBuilder::pop() {
    if (!stack_.empty()) { cur_ = stack_.back(); stack_.pop_back(); nrmDirty_ = true; }
}
// Local transforms are applied before the current one: M = T_local * cur (raylib row-vector order)
void MeshBuilder::translate(float x, float y, float z) { cur_ = MatrixMultiply(MatrixTranslate(x, y, z), cur_); nrmDirty_ = true; }
void MeshBuilder::rotateX(float r) { cur_ = MatrixMultiply(MatrixRotateX(r), cur_); nrmDirty_ = true; }
void MeshBuilder::rotateY(float r) { cur_ = MatrixMultiply(MatrixRotateY(r), cur_); nrmDirty_ = true; }
void MeshBuilder::rotateZ(float r) { cur_ = MatrixMultiply(MatrixRotateZ(r), cur_); nrmDirty_ = true; }
void MeshBuilder::scale(float x, float y, float z) { cur_ = MatrixMultiply(MatrixScale(x, y, z), cur_); nrmDirty_ = true; }

Vector3 MeshBuilder::xfP(Vector3 p) const { return Vector3Transform(p, cur_); }
Vector3 MeshBuilder::xfN(Vector3 n) const {
    if (nrmDirty_) {
        auto self = const_cast<MeshBuilder*>(this);
        self->nrm_ = MatrixTranspose(MatrixInvert(cur_));
        self->nrmDirty_ = false;
    }
    Vector3 r = {nrm_.m0 * n.x + nrm_.m4 * n.y + nrm_.m8 * n.z, nrm_.m1 * n.x + nrm_.m5 * n.y + nrm_.m9 * n.z,
                 nrm_.m2 * n.x + nrm_.m6 * n.y + nrm_.m10 * n.z};
    return Vector3Normalize(r);
}

float MeshBuilder::density() const {
    if (uvDensity_ > 0) return uvDensity_;
    float d = gfx::material(mat_).uvScale;
    return d > 0 ? d : 1.0f;
}

void MeshBuilder::emit(const Vector3& p, const Vector3& n, Vector2 uv, Color c) {
    Bucket& b = bucket();
    b.pos.insert(b.pos.end(), {p.x, p.y, p.z});
    b.nrm.insert(b.nrm.end(), {n.x, n.y, n.z});
    b.uv.insert(b.uv.end(), {uv.x, uv.y});
    b.col.insert(b.col.end(), {c.r, c.g, c.b, c.a});
    if (!hasBounds_) { bounds_ = {p, p}; hasBounds_ = true; }
    bounds_.min = Vector3Min(bounds_.min, p);
    bounds_.max = Vector3Max(bounds_.max, p);
}

// local-space triangle with flat normal
void MeshBuilder::emitTri(Vector3 a, Vector3 b, Vector3 c, Vector2 ua, Vector2 ub, Vector2 uc, Color col) {
    Vector3 wa = xfP(a), wb = xfP(b), wc = xfP(c);
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(wb, wa), Vector3Subtract(wc, wa)));
    emit(wa, n, ua, col);
    emit(wb, n, ub, col);
    emit(wc, n, uc, col);
}

void MeshBuilder::quadUV(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, Vector2 uv0, Vector2 uv1) {
    emitTri(a, b, c, {uv0.x, uv1.y}, {uv1.x, uv1.y}, {uv1.x, uv0.y}, col);
    emitTri(a, c, d, {uv0.x, uv1.y}, {uv1.x, uv0.y}, {uv0.x, uv0.y}, col);
}

void MeshBuilder::quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
    float k = density();
    float w = Vector3Distance(a, b) * k, h = Vector3Distance(b, c) * k;
    quadUV(a, b, c, d, col, {0, 0}, {w, h});
}

void MeshBuilder::triangle(Vector3 a, Vector3 b, Vector3 c, Color col) {
    float k = density();
    emitTri(a, b, c, {0, 0}, {Vector3Distance(a, b) * k, 0}, {0, Vector3Distance(a, c) * k}, col);
}

void MeshBuilder::box(Vector3 c, Vector3 s, Color col) {
    float x0 = c.x - s.x / 2, x1 = c.x + s.x / 2, y0 = c.y - s.y / 2, y1 = c.y + s.y / 2, z0 = c.z - s.z / 2, z1 = c.z + s.z / 2;
    float k = density();
    // offset UVs by world-ish position so adjacent boxes do not repeat identically
    float ox = c.x * k * 0.37f, oz = c.z * k * 0.29f;
    auto face = [&](Vector3 a, Vector3 b, Vector3 cc, Vector3 d, float uw, float vh) {
        quadUV(a, b, cc, d, col, {ox, 0}, {ox + uw * k, vh * k});
    };
    face({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, s.x, s.y);   // +Z
    face({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, s.x, s.y);   // -Z
    face({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, s.z, s.y);   // +X
    face({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, s.z, s.y);   // -X
    quadUV({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, col, {ox, oz}, {ox + s.x * k, oz + s.z * k});  // +Y
    quadUV({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, col, {ox, oz}, {ox + s.x * k, oz + s.z * k});  // -Y
}

void MeshBuilder::boxLabel(Vector3 c, Vector3 s, Color col) {
    float x0 = c.x - s.x / 2, x1 = c.x + s.x / 2, y0 = c.y - s.y / 2, y1 = c.y + s.y / 2, z0 = c.z - s.z / 2, z1 = c.z + s.z / 2;
    quadUV({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, col, {0, 0}, {1, 1});
    quadUV({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, col, {0, 0}, {1, 1});
    quadUV({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, col, {0, 0}, {1, 1});
    quadUV({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, col, {0, 0}, {1, 1});
    quadUV({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, col, {0, 0}, {0.01f, 0.01f});
    quadUV({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, col, {0, 0}, {0.01f, 0.01f});
}

void MeshBuilder::plane(float cx, float y, float cz, float w, float d, Color col) {
    float k = density();
    float x0 = cx - w / 2, x1 = cx + w / 2, z0 = cz - d / 2, z1 = cz + d / 2;
    quadUV({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, col, {x0 * k, z0 * k}, {x1 * k, z1 * k});
}

void MeshBuilder::cylinder(Vector3 c, float rT, float rB, float h, Color col, int seg, bool caps) {
    if (seg < 3) seg = 3;
    float y0 = c.y - h / 2, y1 = c.y + h / 2;
    float k = density();
    float circ = 2 * PI_F * std::max(rT, rB) * k;
    for (int i = 0; i < seg; i++) {
        float a0 = 2 * PI_F * i / seg, a1 = 2 * PI_F * (i + 1) / seg;
        Vector3 b0 = {c.x + sinf(a0) * rB, y0, c.z + cosf(a0) * rB}, b1 = {c.x + sinf(a1) * rB, y0, c.z + cosf(a1) * rB};
        Vector3 t0 = {c.x + sinf(a0) * rT, y1, c.z + cosf(a0) * rT}, t1 = {c.x + sinf(a1) * rT, y1, c.z + cosf(a1) * rT};
        // smooth side normals
        float slope = (rB - rT) / h;
        Vector3 n0 = xfN(Vector3Normalize({sinf(a0), slope, cosf(a0)}));
        Vector3 n1 = xfN(Vector3Normalize({sinf(a1), slope, cosf(a1)}));
        float u0 = circ * i / seg, u1 = circ * (i + 1) / seg, v1 = h * k;
        Vector3 wb0 = xfP(b0), wb1 = xfP(b1), wt0 = xfP(t0), wt1 = xfP(t1);
        emit(wb0, n0, {u0, v1}, col); emit(wb1, n1, {u1, v1}, col); emit(wt1, n1, {u1, 0}, col);
        emit(wb0, n0, {u0, v1}, col); emit(wt1, n1, {u1, 0}, col); emit(wt0, n0, {u0, 0}, col);
        if (caps) {
            if (rT > 0) emitTri({c.x, y1, c.z}, t0, t1, {0.5f, 0.5f}, {0.5f + sinf(a0) * 0.5f, 0.5f + cosf(a0) * 0.5f}, {0.5f + sinf(a1) * 0.5f, 0.5f + cosf(a1) * 0.5f}, col);
            if (rB > 0) emitTri({c.x, y0, c.z}, b1, b0, {0.5f, 0.5f}, {0.5f + sinf(a1) * 0.5f, 0.5f + cosf(a1) * 0.5f}, {0.5f + sinf(a0) * 0.5f, 0.5f + cosf(a0) * 0.5f}, col);
        }
    }
}

void MeshBuilder::sphereCap(Vector3 c, float r, Color col, float th0, float thL, int rings, int seg) {
    if (rings < 2) rings = 2;
    if (seg < 3) seg = 3;
    auto P = [&](int ri, int si, Vector3& pos, Vector3& n) {
        float th = th0 + thL * ri / rings, ph = 2 * PI_F * si / seg;
        n = {sinf(th) * sinf(ph), cosf(th), sinf(th) * cosf(ph)};
        pos = {c.x + n.x * r, c.y + n.y * r, c.z + n.z * r};
    };
    for (int i = 0; i < rings; i++)
        for (int j = 0; j < seg; j++) {
            Vector3 p00, p01, p10, p11, n00, n01, n10, n11;
            P(i, j, p00, n00); P(i, j + 1, p01, n01); P(i + 1, j, p10, n10); P(i + 1, j + 1, p11, n11);
            Vector2 u00 = {(float)j / seg, (float)i / rings}, u01 = {(float)(j + 1) / seg, (float)i / rings};
            Vector2 u10 = {(float)j / seg, (float)(i + 1) / rings}, u11 = {(float)(j + 1) / seg, (float)(i + 1) / rings};
            Vector3 w00 = xfP(p00), w01 = xfP(p01), w10 = xfP(p10), w11 = xfP(p11);
            Vector3 m00 = xfN(n00), m01 = xfN(n01), m10 = xfN(n10), m11 = xfN(n11);
            emit(w00, m00, u00, col); emit(w10, m10, u10, col); emit(w11, m11, u11, col);
            emit(w00, m00, u00, col); emit(w11, m11, u11, col); emit(w01, m01, u01, col);
        }
}

void MeshBuilder::sphere(Vector3 c, float r, Color col, int rings, int seg) { sphereCap(c, r, col, 0, PI_F, rings, seg); }

void MeshBuilder::torus(Vector3 c, float R, float t, Color col, int rs, int ts, float arc) {
    auto P = [&](int i, int j, Vector3& p, Vector3& n) {
        float u = arc * j / ts, v = 2 * PI_F * i / rs;
        Vector3 center = {cosf(u) * R, sinf(u) * R, 0};
        p = {c.x + (R + t * cosf(v)) * cosf(u), c.y + (R + t * cosf(v)) * sinf(u), c.z + t * sinf(v)};
        n = Vector3Normalize(Vector3Subtract(Vector3Subtract(p, c), center));
    };
    for (int i = 0; i < rs; i++)
        for (int j = 0; j < ts; j++) {
            Vector3 a, b, cc, d, na, nb, nc, nd;
            P(i, j, a, na); P(i + 1, j, b, nb); P(i + 1, j + 1, cc, nc); P(i, j + 1, d, nd);
            Vector3 wa = xfP(a), wb = xfP(b), wc = xfP(cc), wd = xfP(d);
            Vector3 ma = xfN(na), mb = xfN(nb), mc = xfN(nc), md = xfN(nd);
            Vector2 uv = {(float)j / ts, (float)i / rs};
            emit(wa, ma, uv, col); emit(wd, md, uv, col); emit(wc, mc, uv, col);
            emit(wa, ma, uv, col); emit(wc, mc, uv, col); emit(wb, mb, uv, col);
        }
}

void MeshBuilder::tube(const std::vector<Vector3>& pts, float r, Color col, int sides) {
    for (size_t i = 0; i + 1 < pts.size(); i++) {
        Vector3 a = pts[i], b = pts[i + 1];
        Vector3 d = Vector3Subtract(b, a);
        float len = Vector3Length(d);
        if (len < 1e-5f) continue;
        Vector3 dir = Vector3Scale(d, 1 / len);
        // rotation taking Y axis to dir
        Vector3 axis = Vector3CrossProduct({0, 1, 0}, dir);
        float ang = acosf(std::clamp(dir.y, -1.0f, 1.0f));
        push();
        translate((a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2);
        if (Vector3Length(axis) > 1e-5f) cur_ = MatrixMultiply(MatrixRotate(Vector3Normalize(axis), ang), cur_);
        else if (dir.y < 0) rotateX(PI_F);
        nrmDirty_ = true;
        cylinder({0, 0, 0}, r, r, len + r * 0.5f, col, sides, false);
        pop();
    }
}

bool MeshBuilder::empty() const {
    for (auto& [k, b] : buckets_) if (!b.pos.empty()) return false;
    return true;
}
size_t MeshBuilder::vertexCount() const {
    size_t n = 0;
    for (auto& [k, b] : buckets_) n += b.pos.size() / 3;
    return n;
}

void MeshBuilder::clear() {
    buckets_.clear();
    hasBounds_ = false;
    bounds_ = {{0, 0, 0}, {0, 0, 0}};
}

gfx::MeshSet MeshBuilder::build() {
    gfx::MeshSet ms;
    ms.bounds = bounds_;
    for (auto& [mid, b] : buckets_) {
        size_t vc = b.pos.size() / 3;
        if (!vc) continue;
        // split very large buckets (keeps buffers reasonable on mobile)
        const size_t kMax = 600000;
        for (size_t start = 0; start < vc; start += kMax) {
            size_t n = std::min(kMax, vc - start);
            n -= n % 3;
            Mesh m{};
            m.vertexCount = (int)n;
            m.triangleCount = (int)(n / 3);
            m.vertices = (float*)RL_MALLOC(n * 3 * sizeof(float));
            m.normals = (float*)RL_MALLOC(n * 3 * sizeof(float));
            m.texcoords = (float*)RL_MALLOC(n * 2 * sizeof(float));
            m.colors = (unsigned char*)RL_MALLOC(n * 4);
            memcpy(m.vertices, b.pos.data() + start * 3, n * 3 * sizeof(float));
            memcpy(m.normals, b.nrm.data() + start * 3, n * 3 * sizeof(float));
            memcpy(m.texcoords, b.uv.data() + start * 2, n * 2 * sizeof(float));
            memcpy(m.colors, b.col.data() + start * 4, n * 4);
            UploadMesh(&m, false);
            // CPU copies are not needed after upload
            RL_FREE(m.vertices); m.vertices = nullptr;
            RL_FREE(m.normals); m.normals = nullptr;
            RL_FREE(m.texcoords); m.texcoords = nullptr;
            RL_FREE(m.colors); m.colors = nullptr;
            ms.parts.push_back({m, mid});
        }
    }
    clear();
    return ms;
}

}  // namespace models
