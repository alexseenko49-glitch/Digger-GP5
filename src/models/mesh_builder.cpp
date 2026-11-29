#include "models/mesh_builder.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace models {

static constexpr float PI_F = 3.14159265f;
bool MeshBuilder::generateTangents = true;
float MeshBuilder::chunkSize = 40.0f;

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

Vector2 MeshBuilder::worldPlanarUV(const Vector3& p, const Vector3& n) const {
    float k = density();
    float ax = fabsf(n.x), ay = fabsf(n.y), az = fabsf(n.z);
    if (ay >= ax && ay >= az) return {p.x * k, p.z * k};
    if (ax >= az) return {(n.x > 0 ? -p.z : p.z) * k, -p.y * k};
    return {(n.z > 0 ? p.x : -p.x) * k, -p.y * k};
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
    Vector3 cr = Vector3CrossProduct(Vector3Subtract(wb, wa), Vector3Subtract(wc, wa));
    float len = Vector3Length(cr);
    if (len < 1e-12f) return;
    Vector3 n = Vector3Scale(cr, 1.0f / len);
    if (worldUV_) { ua = worldPlanarUV(wa, n); ub = worldPlanarUV(wb, n); uc = worldPlanarUV(wc, n); }
    emit(wa, n, ua, col);
    emit(wb, n, ub, col);
    emit(wc, n, uc, col);
}

void MeshBuilder::emitTriW(const Vector3* p, const Vector3* n, const Vector2* uv, const Color* col) {
    Vector3 cr = Vector3CrossProduct(Vector3Subtract(p[1], p[0]), Vector3Subtract(p[2], p[0]));
    float len = Vector3Length(cr);
    if (len < 1e-12f) return;
    if (worldUV_) {
        Vector3 fn = Vector3Scale(cr, 1.0f / len);
        for (int i = 0; i < 3; i++) emit(p[i], n[i], worldPlanarUV(p[i], fn), col[i]);
        return;
    }
    for (int i = 0; i < 3; i++) emit(p[i], n[i], uv[i], col[i]);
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

void MeshBuilder::box(Vector3 c, Vector3 s, Color col) { boxFaces(c, s, 63u, col); }

void MeshBuilder::boxFaces(Vector3 c, Vector3 s, unsigned f, Color col) {
    float x0 = c.x - s.x / 2, x1 = c.x + s.x / 2, y0 = c.y - s.y / 2, y1 = c.y + s.y / 2, z0 = c.z - s.z / 2, z1 = c.z + s.z / 2;
    float k = density();
    // offset UVs by position so adjacent boxes do not repeat identically
    float ox = c.x * k * 0.37f, oz = c.z * k * 0.29f;
    auto face = [&](Vector3 a, Vector3 b, Vector3 cc, Vector3 d, float uw, float vh) {
        quadUV(a, b, cc, d, col, {ox, 0}, {ox + uw * k, vh * k});
    };
    if (f & 16) face({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, s.x, s.y);   // +Z
    if (f & 32) face({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, s.x, s.y);   // -Z
    if (f & 1) face({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, s.z, s.y);    // +X
    if (f & 2) face({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, s.z, s.y);    // -X
    if (f & 4) quadUV({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, col, {ox, oz}, {ox + s.x * k, oz + s.z * k});  // +Y
    if (f & 8) quadUV({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, col, {ox, oz}, {ox + s.x * k, oz + s.z * k});  // -Y
}

void MeshBuilder::boxLabel(Vector3 c, Vector3 s, Color col) {
    bool w = worldUV(false);
    float x0 = c.x - s.x / 2, x1 = c.x + s.x / 2, y0 = c.y - s.y / 2, y1 = c.y + s.y / 2, z0 = c.z - s.z / 2, z1 = c.z + s.z / 2;
    quadUV({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, col, {0, 0}, {1, 1});
    quadUV({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, col, {0, 0}, {1, 1});
    quadUV({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, col, {0, 0}, {1, 1});
    quadUV({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, col, {0, 0}, {1, 1});
    quadUV({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, col, {0, 0}, {0.01f, 0.01f});
    quadUV({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, col, {0, 0}, {0.01f, 0.01f});
    worldUV(w);
}

void MeshBuilder::bevelBox(Vector3 c, Vector3 s, float b, Color col) {
    float hx = s.x / 2, hy = s.y / 2, hz = s.z / 2;
    b = std::min(b, std::min(hx, std::min(hy, hz)) * 0.95f);
    if (b <= 1e-4f) { box(c, s, col); return; }
    float ix = hx - b, iy = hy - b, iz = hz - b;
    float k = density();
    // emit a convex planar polygon given in local coords (relative to c), oriented outward
    auto poly = [&](std::initializer_list<Vector3> il) {
        Vector3 p[4];
        int n = 0;
        for (auto& v : il) p[n++] = v;
        Vector3 nn = {0, 0, 0}, cen = {0, 0, 0};
        for (int i = 0; i < n; i++) {
            const Vector3 &a = p[i], &bb = p[(i + 1) % n];
            nn.x += (a.y - bb.y) * (a.z + bb.z);
            nn.y += (a.z - bb.z) * (a.x + bb.x);
            nn.z += (a.x - bb.x) * (a.y + bb.y);
            cen = Vector3Add(cen, a);
        }
        if (Vector3DotProduct(nn, cen) < 0) std::reverse(p, p + n);
        nn = Vector3Normalize(nn);
        float ax = fabsf(nn.x), ay = fabsf(nn.y), az = fabsf(nn.z);
        auto uv = [&](Vector3 v) -> Vector2 {
            if (ay >= ax && ay >= az) return {(v.x + c.x) * k, (v.z + c.z) * k};
            if (ax >= az) return {(nn.x > 0 ? -v.z : v.z) * k, -v.y * k};
            return {(nn.z > 0 ? v.x : -v.x) * k, -v.y * k};
        };
        for (int i = 1; i + 1 < n; i++)
            emitTri(Vector3Add(p[0], c), Vector3Add(p[i], c), Vector3Add(p[i + 1], c), uv(p[0]), uv(p[i]), uv(p[i + 1]), col);
    };
    for (float sg : {-1.0f, 1.0f}) {
        poly({{-ix, -iy, sg * hz}, {ix, -iy, sg * hz}, {ix, iy, sg * hz}, {-ix, iy, sg * hz}});
        poly({{sg * hx, -iy, -iz}, {sg * hx, iy, -iz}, {sg * hx, iy, iz}, {sg * hx, -iy, iz}});
        poly({{-ix, sg * hy, -iz}, {ix, sg * hy, -iz}, {ix, sg * hy, iz}, {-ix, sg * hy, iz}});
    }
    for (float a : {-1.0f, 1.0f})
        for (float d : {-1.0f, 1.0f}) {
            // edges parallel to X, Y, Z
            poly({{-ix, a * iy, d * hz}, {ix, a * iy, d * hz}, {ix, a * hy, d * iz}, {-ix, a * hy, d * iz}});
            poly({{a * ix, -iy, d * hz}, {a * ix, iy, d * hz}, {a * hx, iy, d * iz}, {a * hx, -iy, d * iz}});
            poly({{a * hx, d * iy, -iz}, {a * hx, d * iy, iz}, {a * ix, d * hy, iz}, {a * ix, d * hy, -iz}});
        }
    for (float sx : {-1.0f, 1.0f})
        for (float sy : {-1.0f, 1.0f})
            for (float sz : {-1.0f, 1.0f}) poly({{sx * ix, sy * iy, sz * hz}, {sx * ix, sy * hy, sz * iz}, {sx * hx, sy * iy, sz * iz}});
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
    float slope = (rB - rT) / h;
    for (int i = 0; i < seg; i++) {
        float a0 = 2 * PI_F * i / seg, a1 = 2 * PI_F * (i + 1) / seg;
        Vector3 b0 = {c.x + sinf(a0) * rB, y0, c.z + cosf(a0) * rB}, b1 = {c.x + sinf(a1) * rB, y0, c.z + cosf(a1) * rB};
        Vector3 t0 = {c.x + sinf(a0) * rT, y1, c.z + cosf(a0) * rT}, t1 = {c.x + sinf(a1) * rT, y1, c.z + cosf(a1) * rT};
        Vector3 n0 = xfN(Vector3Normalize({sinf(a0), slope, cosf(a0)}));
        Vector3 n1 = xfN(Vector3Normalize({sinf(a1), slope, cosf(a1)}));
        float u0 = circ * i / seg, u1 = circ * (i + 1) / seg, v1 = h * k;
        Vector3 wb0 = xfP(b0), wb1 = xfP(b1), wt0 = xfP(t0), wt1 = xfP(t1);
        emit(wb0, n0, {u0, v1}, col); emit(wb1, n1, {u1, v1}, col); emit(wt1, n1, {u1, 0}, col);
        emit(wb0, n0, {u0, v1}, col); emit(wt1, n1, {u1, 0}, col); emit(wt0, n0, {u0, 0}, col);
        if (caps) {
            float rk = k;
            if (rT > 0) emitTri({c.x, y1, c.z}, t0, t1, {0, 0}, {sinf(a0) * rT * rk, cosf(a0) * rT * rk}, {sinf(a1) * rT * rk, cosf(a1) * rT * rk}, col);
            if (rB > 0) emitTri({c.x, y0, c.z}, b1, b0, {0, 0}, {sinf(a1) * rB * rk, cosf(a1) * rB * rk}, {sinf(a0) * rB * rk, cosf(a0) * rB * rk}, col);
        }
    }
}

void MeshBuilder::sphereCap(Vector3 c, float r, Color col, float th0, float thL, int rings, int seg) {
    if (rings < 2) rings = 2;
    if (seg < 3) seg = 3;
    float k = density();
    auto P = [&](int ri, int si, Vector3& pos, Vector3& n) {
        float th = th0 + thL * ri / rings, ph = 2 * PI_F * si / seg;
        n = {sinf(th) * sinf(ph), cosf(th), sinf(th) * cosf(ph)};
        pos = {c.x + n.x * r, c.y + n.y * r, c.z + n.z * r};
    };
    float uS = 2 * PI_F * r * k, vS = thL * r * k;
    for (int i = 0; i < rings; i++)
        for (int j = 0; j < seg; j++) {
            Vector3 p00, p01, p10, p11, n00, n01, n10, n11;
            P(i, j, p00, n00); P(i, j + 1, p01, n01); P(i + 1, j, p10, n10); P(i + 1, j + 1, p11, n11);
            Vector2 u00 = {uS * j / seg, vS * i / rings}, u01 = {uS * (j + 1) / seg, vS * i / rings};
            Vector2 u10 = {uS * j / seg, vS * (i + 1) / rings}, u11 = {uS * (j + 1) / seg, vS * (i + 1) / rings};
            Vector3 w00 = xfP(p00), w01 = xfP(p01), w10 = xfP(p10), w11 = xfP(p11);
            Vector3 m00 = xfN(n00), m01 = xfN(n01), m10 = xfN(n10), m11 = xfN(n11);
            emit(w00, m00, u00, col); emit(w10, m10, u10, col); emit(w11, m11, u11, col);
            emit(w00, m00, u00, col); emit(w11, m11, u11, col); emit(w01, m01, u01, col);
        }
}

void MeshBuilder::sphere(Vector3 c, float r, Color col, int rings, int seg) { sphereCap(c, r, col, 0, PI_F, rings, seg); }

void MeshBuilder::torus(Vector3 c, float R, float t, Color col, int rs, int ts, float arc) {
    float k = density();
    auto P = [&](int i, int j, Vector3& p, Vector3& n) {
        float u = arc * j / ts, v = 2 * PI_F * i / rs;
        n = {cosf(v) * cosf(u), cosf(v) * sinf(u), sinf(v)};
        p = {c.x + (R + t * cosf(v)) * cosf(u), c.y + (R + t * cosf(v)) * sinf(u), c.z + t * sinf(v)};
    };
    for (int i = 0; i < rs; i++)
        for (int j = 0; j < ts; j++) {
            Vector3 a, b, cc, d, na, nb, nc, nd;
            P(i, j, a, na); P(i + 1, j, b, nb); P(i + 1, j + 1, cc, nc); P(i, j + 1, d, nd);
            Vector3 wa = xfP(a), wb = xfP(b), wc = xfP(cc), wd = xfP(d);
            Vector3 ma = xfN(na), mb = xfN(nb), mc = xfN(nc), md = xfN(nd);
            float u0 = arc * R * k * j / ts, u1 = arc * R * k * (j + 1) / ts, v0 = 2 * PI_F * t * k * i / rs, v1 = 2 * PI_F * t * k * (i + 1) / rs;
            emit(wa, ma, {u0, v0}, col); emit(wd, md, {u1, v0}, col); emit(wc, mc, {u1, v1}, col);
            emit(wa, ma, {u0, v0}, col); emit(wc, mc, {u1, v1}, col); emit(wb, mb, {u0, v1}, col);
        }
}

// ------------------------------------------------------------------------------------------
// generic surface with crease-angle smoothing

void MeshBuilder::surface(const std::vector<std::vector<Vector3>>& grid, Color col, bool closedU, float crease, bool flip) {
    surfaceImpl(grid, nullptr, col, closedU, crease, flip);
}
void MeshBuilder::surface(const std::vector<std::vector<Vector3>>& grid, const std::vector<std::vector<Color>>& cols, bool closedU, float crease, bool flip) {
    surfaceImpl(grid, &cols, WHITE, closedU, crease, flip);
}

void MeshBuilder::surfaceImpl(const std::vector<std::vector<Vector3>>& grid, const std::vector<std::vector<Color>>* cols, Color col, bool closedU, float crease, bool flip) {
    int R = (int)grid.size();
    if (R < 2) return;
    int C = (int)grid[0].size();
    for (auto& row : grid) if ((int)row.size() != C) return;
    if (C < 2) return;
    int CU = closedU ? C : C - 1;   // quads per row
    int RV = R - 1;
    std::vector<Vector3> W((size_t)R * C);
    for (int i = 0; i < R; i++)
        for (int j = 0; j < C; j++) W[(size_t)i * C + j] = xfP(grid[i][j]);
    auto at = [&](int i, int j) -> const Vector3& { return W[(size_t)i * C + (j % C)]; };
    // face normals
    std::vector<Vector3> FN((size_t)RV * CU);
    std::vector<char> FOK((size_t)RV * CU);
    for (int i = 0; i < RV; i++)
        for (int j = 0; j < CU; j++) {
            Vector3 a = at(i, j), b = at(i, j + 1), c = at(i + 1, j + 1), d = at(i + 1, j);
            Vector3 n = Vector3CrossProduct(Vector3Subtract(c, a), Vector3Subtract(d, b));
            float l = Vector3Length(n);
            FOK[(size_t)i * CU + j] = l > 1e-12f;
            n = l > 1e-12f ? Vector3Scale(n, 1.0f / l) : Vector3{0, 1, 0};
            if (flip) n = Vector3Negate(n);
            FN[(size_t)i * CU + j] = n;
        }
    float cosC = cosf(crease * DEG2RAD);
    // vertex normal for corner (vi, vj) of face (fi, fj)
    auto vnorm = [&](int fi, int fj, int vi, int vj) {
        Vector3 fnn = FN[(size_t)fi * CU + fj];
        if (crease <= 0.01f) return fnn;
        Vector3 acc = {0, 0, 0};
        for (int di = -1; di <= 0; di++)
            for (int dj = -1; dj <= 0; dj++) {
                int qi = vi + di, qj = vj + dj;
                if (qi < 0 || qi >= RV) continue;
                if (closedU) qj = (qj + CU) % CU;
                else if (qj < 0 || qj >= CU) continue;
                if (!FOK[(size_t)qi * CU + qj]) continue;
                Vector3 q = FN[(size_t)qi * CU + qj];
                if (Vector3DotProduct(q, fnn) >= cosC) acc = Vector3Add(acc, q);
            }
        float l = Vector3Length(acc);
        return l > 1e-6f ? Vector3Scale(acc, 1.0f / l) : fnn;
    };
    // UVs: arc length along u per row, along v per column
    float k = density();
    std::vector<float> U((size_t)R * (CU + 1)), V((size_t)R * (CU + 1));
    for (int i = 0; i < R; i++) {
        float acc = 0;
        U[(size_t)i * (CU + 1)] = 0;
        for (int j = 0; j < CU; j++) { acc += Vector3Distance(at(i, j), at(i, j + 1)); U[(size_t)i * (CU + 1) + j + 1] = acc * k; }
    }
    for (int j = 0; j <= CU; j++) {
        float acc = 0;
        V[j] = 0;
        for (int i = 1; i < R; i++) { acc += Vector3Distance(at(i - 1, j), at(i, j)); V[(size_t)i * (CU + 1) + j] = acc * k; }
    }
    auto uvAt = [&](int i, int j) -> Vector2 { return {U[(size_t)i * (CU + 1) + j], V[(size_t)i * (CU + 1) + j]}; };
    for (int i = 0; i < RV; i++)
        for (int j = 0; j < CU; j++) {
            if (!FOK[(size_t)i * CU + j]) continue;
            int ci[4] = {i, i, i + 1, i + 1}, cj[4] = {j, j + 1, j + 1, j};
            Vector3 P[4], N[4];
            Vector2 T[4];
            Color K[4];
            for (int q = 0; q < 4; q++) {
                K[q] = cols ? (*cols)[ci[q]][cj[q] % C] : col;
                P[q] = at(ci[q], cj[q]);
                N[q] = vnorm(i, j, ci[q], cj[q]);
                T[q] = uvAt(ci[q], cj[q]);
            }
            int tri[2][3] = {{0, 1, 2}, {0, 2, 3}};
            for (auto& t : tri) {
                Vector3 pp[3], nn[3];
                Vector2 tt[3];
                Color kk[3];
                for (int q = 0; q < 3; q++) {
                    int s = flip ? t[2 - q] : t[q];
                    pp[q] = P[s]; nn[q] = N[s]; tt[q] = T[s]; kk[q] = K[s];
                }
                emitTriW(pp, nn, tt, kk);
            }
        }
}

void MeshBuilder::lathe(const std::vector<Vector2>& prof, Color col, int seg, float crease, float arc, float arcStart) {
    if (prof.size() < 2) return;
    if (seg < 3) seg = 3;
    bool full = fabsf(arc - 2 * PI_F) < 1e-3f;
    int cols = full ? seg : seg + 1;
    std::vector<std::vector<Vector3>> g(prof.size(), std::vector<Vector3>(cols));
    for (size_t i = 0; i < prof.size(); i++)
        for (int j = 0; j < cols; j++) {
            float a = arcStart + arc * j / seg;
            g[i][j] = {sinf(a) * prof[i].x, prof[i].y, cosf(a) * prof[i].x};
        }
    surface(g, col, full, crease);
}

static float signedArea(const std::vector<Vector2>& p) {
    float a = 0;
    for (size_t i = 0; i < p.size(); i++) {
        const Vector2 &u = p[i], &v = p[(i + 1) % p.size()];
        a += u.x * v.y - v.x * u.y;
    }
    return a * 0.5f;
}

std::vector<int> MeshBuilder::triangulate(const std::vector<Vector2>& poly) {
    std::vector<int> out;
    int n = (int)poly.size();
    if (n < 3) return out;
    std::vector<int> idx(n);
    bool ccw = signedArea(poly) > 0;
    for (int i = 0; i < n; i++) idx[i] = ccw ? i : n - 1 - i;
    auto cross = [](Vector2 a, Vector2 b, Vector2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
    auto inside = [&](Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
        return cross(a, b, p) >= -1e-9f && cross(b, c, p) >= -1e-9f && cross(c, a, p) >= -1e-9f;
    };
    int guard = 0;
    while (idx.size() > 3 && guard++ < 10000) {
        bool clipped = false;
        int m = (int)idx.size();
        for (int i = 0; i < m; i++) {
            int ia = idx[(i + m - 1) % m], ib = idx[i], ic = idx[(i + 1) % m];
            Vector2 a = poly[ia], b = poly[ib], c = poly[ic];
            if (cross(a, b, c) <= 1e-10f) continue;   // reflex or degenerate
            bool ear = true;
            for (int q = 0; q < m && ear; q++) {
                int iq = idx[q];
                if (iq == ia || iq == ib || iq == ic) continue;
                Vector2 p = poly[iq];
                if ((p.x == a.x && p.y == a.y) || (p.x == b.x && p.y == b.y) || (p.x == c.x && p.y == c.y)) continue;
                if (inside(p, a, b, c)) ear = false;
            }
            if (!ear) continue;
            out.insert(out.end(), {ia, ib, ic});
            idx.erase(idx.begin() + i);
            clipped = true;
            break;
        }
        if (!clipped) {   // degenerate input: drop a vertex to make progress
            int ia = idx[0], ib = idx[1], ic = idx[2];
            out.insert(out.end(), {ia, ib, ic});
            idx.erase(idx.begin() + 1);
        }
    }
    if (idx.size() == 3) out.insert(out.end(), {idx[0], idx[1], idx[2]});
    return out;
}

void MeshBuilder::polygon(const std::vector<Vector2>& poly, float z, Color col, bool facePlusZ) {
    std::vector<int> t = triangulate(poly);
    float k = density();
    for (size_t i = 0; i + 2 < t.size(); i += 3) {
        Vector2 a = poly[t[i]], b = poly[t[i + 1]], c = poly[t[i + 2]];
        // triangulate() yields CCW (seen from +Z) triangles
        if (facePlusZ)
            emitTri({a.x, a.y, z}, {b.x, b.y, z}, {c.x, c.y, z}, {a.x * k, -a.y * k}, {b.x * k, -b.y * k}, {c.x * k, -c.y * k}, col);
        else
            emitTri({a.x, a.y, z}, {c.x, c.y, z}, {b.x, b.y, z}, {-a.x * k, -a.y * k}, {-c.x * k, -c.y * k}, {-b.x * k, -b.y * k}, col);
    }
}

static std::vector<Vector2> insetPoly(const std::vector<Vector2>& p, float d) {
    // p is CCW; positive d moves edges inward
    int n = (int)p.size();
    std::vector<Vector2> o(n);
    for (int i = 0; i < n; i++) {
        Vector2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
        Vector2 e1 = Vector2Normalize(Vector2Subtract(b, a)), e2 = Vector2Normalize(Vector2Subtract(c, b));
        Vector2 n1 = {-e1.y, e1.x}, n2 = {-e2.y, e2.x};
        Vector2 m = Vector2Add(n1, n2);
        float ml = Vector2Length(m);
        if (ml < 1e-5f) { o[i] = Vector2Add(b, Vector2Scale(n1, d)); continue; }
        m = Vector2Scale(m, 1.0f / ml);
        float dd = Vector2DotProduct(m, n1);
        float len = d / std::max(dd, 0.35f);
        o[i] = Vector2Add(b, Vector2Scale(m, len));
    }
    return o;
}

void MeshBuilder::extrude(const std::vector<Vector2>& poly0, float z0, float z1, Color col, float bevel, float crease, bool caps) {
    if (poly0.size() < 3) return;
    std::vector<Vector2> poly = poly0;
    if (signedArea(poly) < 0) std::reverse(poly.begin(), poly.end());
    if (z1 < z0) std::swap(z0, z1);
    bevel = std::min(bevel, (z1 - z0) * 0.45f);
    std::vector<std::vector<Vector3>> rings;
    auto ring = [&](const std::vector<Vector2>& p, float z) {
        std::vector<Vector3> r(p.size());
        for (size_t i = 0; i < p.size(); i++) r[i] = {p[i].x, p[i].y, z};
        rings.push_back(r);
    };
    std::vector<Vector2> in = bevel > 0 ? insetPoly(poly, bevel) : poly;
    if (bevel > 0) {
        ring(in, z0); ring(poly, z0 + bevel); ring(poly, z1 - bevel); ring(in, z1);
    } else {
        ring(poly, z0); ring(poly, z1);
    }
    surface(rings, col, true, crease);
    if (caps) {
        polygon(in, z1, col, true);
        polygon(in, z0, col, false);
    }
}

void MeshBuilder::loft(const std::vector<std::vector<Vector3>>& rings, Color col, bool closed, float crease, bool capStart, bool capEnd) {
    if (rings.size() < 2) return;
    surface(rings, col, closed, crease);
    auto cap = [&](const std::vector<Vector3>& r, Vector3 want) {
        // Newell normal -> 2D basis -> triangulate
        Vector3 nn = {0, 0, 0}, cen = {0, 0, 0};
        for (size_t i = 0; i < r.size(); i++) {
            const Vector3 &a = r[i], &b = r[(i + 1) % r.size()];
            nn.x += (a.y - b.y) * (a.z + b.z);
            nn.y += (a.z - b.z) * (a.x + b.x);
            nn.z += (a.x - b.x) * (a.y + b.y);
            cen = Vector3Add(cen, a);
        }
        if (Vector3Length(nn) < 1e-9f) return;
        nn = Vector3Normalize(nn);
        Vector3 ax = fabsf(nn.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
        Vector3 bu = Vector3Normalize(Vector3CrossProduct(ax, nn)), bv = Vector3CrossProduct(nn, bu);
        std::vector<Vector2> p2(r.size());
        for (size_t i = 0; i < r.size(); i++) p2[i] = {Vector3DotProduct(r[i], bu), Vector3DotProduct(r[i], bv)};
        std::vector<int> t = triangulate(p2);
        float k = density();
        for (size_t i = 0; i + 2 < t.size(); i += 3) {
            Vector3 a = r[t[i]], b = r[t[i + 1]], c = r[t[i + 2]];
            Vector3 tn = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
            Vector2 ua = Vector2Scale(p2[t[i]], k), ub = Vector2Scale(p2[t[i + 1]], k), uc = Vector2Scale(p2[t[i + 2]], k);
            if (Vector3DotProduct(tn, want) < 0) emitTri(a, c, b, ua, uc, ub, col);
            else emitTri(a, b, c, ua, ub, uc, col);
        }
    };
    auto centroid = [](const std::vector<Vector3>& r) {
        Vector3 c = {0, 0, 0};
        for (auto& p : r) c = Vector3Add(c, p);
        return Vector3Scale(c, 1.0f / r.size());
    };
    Vector3 dir = Vector3Subtract(centroid(rings[1]), centroid(rings[0]));
    Vector3 dirE = Vector3Subtract(centroid(rings.back()), centroid(rings[rings.size() - 2]));
    if (capStart) cap(rings.front(), Vector3Negate(dir));
    if (capEnd) cap(rings.back(), dirE);
}

void MeshBuilder::pipe(const std::vector<Vector3>& pts, float r, Color col, int sides, bool caps, float bendR) {
    pipeImpl(pts, nullptr, r, col, sides, caps, bendR, nullptr);
}
void MeshBuilder::pipeTapered(const std::vector<Vector3>& pts, const std::vector<float>& radii, Color col, int sides, bool caps,
                              const std::vector<Color>* cols) {
    if (radii.size() != pts.size()) return;
    if (cols && cols->size() != pts.size()) cols = nullptr;
    pipeImpl(pts, &radii, radii[0], col, sides, caps, 0, cols);
}

void MeshBuilder::pipeImpl(const std::vector<Vector3>& pts0, const std::vector<float>* radii0, float r, Color col, int sides, bool caps,
                           float bendR, const std::vector<Color>* cols0) {
    // drop duplicate points
    std::vector<Vector3> pts;
    std::vector<float> radii;
    std::vector<Color> cols;
    for (size_t i = 0; i < pts0.size(); i++)
        if (pts.empty() || Vector3Distance(pts.back(), pts0[i]) > 1e-5f) {
            pts.push_back(pts0[i]);
            radii.push_back(radii0 ? (*radii0)[i] : r);
            cols.push_back(cols0 ? (*cols0)[i] : col);
        }
    if (pts.size() < 2) return;
    if (sides < 3) sides = 3;
    // round the bends
    if (bendR > 0 && pts.size() > 2) {
        std::vector<Vector3> o;
        o.push_back(pts[0]);
        for (size_t i = 1; i + 1 < pts.size(); i++) {
            Vector3 a = pts[i - 1], b = pts[i], c = pts[i + 1];
            float la = Vector3Distance(a, b), lc = Vector3Distance(b, c);
            float d = std::min(bendR, std::min(la, lc) * 0.49f);
            Vector3 p0 = Vector3Add(b, Vector3Scale(Vector3Normalize(Vector3Subtract(a, b)), d));
            Vector3 p2 = Vector3Add(b, Vector3Scale(Vector3Normalize(Vector3Subtract(c, b)), d));
            const int S = 5;
            for (int s = 0; s <= S; s++) {
                float t = (float)s / S, u = 1 - t;
                o.push_back(Vector3Add(Vector3Add(Vector3Scale(p0, u * u), Vector3Scale(b, 2 * u * t)), Vector3Scale(p2, t * t)));
            }
        }
        o.push_back(pts.back());
        pts.clear();
        for (auto& p : o)
            if (pts.empty() || Vector3Distance(pts.back(), p) > 1e-5f) pts.push_back(p);
        radii.assign(pts.size(), r);
        cols.assign(pts.size(), col);
    }
    size_t n = pts.size();
    std::vector<Vector3> T(n);
    for (size_t i = 0; i < n; i++) {
        Vector3 d = {0, 0, 0};
        if (i > 0) d = Vector3Add(d, Vector3Normalize(Vector3Subtract(pts[i], pts[i - 1])));
        if (i + 1 < n) d = Vector3Add(d, Vector3Normalize(Vector3Subtract(pts[i + 1], pts[i])));
        T[i] = Vector3Length(d) > 1e-6f ? Vector3Normalize(d) : Vector3Normalize(Vector3Subtract(pts[std::min(i + 1, n - 1)], pts[i > 0 ? i - 1 : 0]));
    }
    Vector3 up = fabsf(T[0].y) < 0.95f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
    Vector3 N = Vector3Normalize(Vector3CrossProduct(up, T[0]));
    std::vector<std::vector<Vector3>> rings(n, std::vector<Vector3>(sides));
    for (size_t i = 0; i < n; i++) {
        if (i > 0) {   // parallel transport
            Vector3 ax = Vector3CrossProduct(T[i - 1], T[i]);
            float s = Vector3Length(ax);
            if (s > 1e-6f) {
                float ang = atan2f(s, Vector3DotProduct(T[i - 1], T[i]));
                N = Vector3RotateByAxisAngle(N, Vector3Scale(ax, 1.0f / s), ang);
            }
            N = Vector3Normalize(Vector3Subtract(N, Vector3Scale(T[i], Vector3DotProduct(N, T[i]))));
        }
        Vector3 B = Vector3CrossProduct(T[i], N);
        // mitre scale at sharp joints
        float sc = 1;
        if (i > 0 && i + 1 < n) {
            Vector3 d0 = Vector3Normalize(Vector3Subtract(pts[i], pts[i - 1]));
            float c = Vector3DotProduct(d0, T[i]);
            sc = 1.0f / std::max(c, 0.5f);
        }
        for (int s = 0; s < sides; s++) {
            float a = 2 * PI_F * s / sides;
            Vector3 off = Vector3Add(Vector3Scale(N, cosf(a) * radii[i]), Vector3Scale(B, sinf(a) * radii[i]));
            rings[i][s] = Vector3Add(pts[i], Vector3Scale(off, sc));
        }
    }
    // rings: N->B is CCW seen from +T, which is the outward orientation for surface()
    if (cols0) {
        std::vector<std::vector<Color>> cg(n);
        for (size_t i = 0; i < n; i++) cg[i].assign(sides, cols[i]);
        surface(rings, cg, true, 70);
        if (caps)
            for (int q = 0; q < sides; q++)
                emitTri(pts[n - 1], rings[n - 1][q], rings[n - 1][(q + 1) % sides], {0, 0}, {0.1f, 0}, {0, 0.1f}, cols[n - 1]);
    } else {
        loft(rings, col, true, 70, caps, caps);
    }
}

void MeshBuilder::tube(const std::vector<Vector3>& pts, float r, Color col, int sides) { pipe(pts, r, col, sides, false, 0); }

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

namespace {
struct VKey {
    float p[3], n[3], t[2];
    unsigned char c[4];
    bool operator==(const VKey& o) const { return memcmp(this, &o, sizeof(VKey)) == 0; }
};
struct VKeyHash {
    size_t operator()(const VKey& k) const {
        const unsigned char* b = (const unsigned char*)&k;
        size_t h = 1469598103934665603ull;
        for (size_t i = 0; i < sizeof(VKey); i++) { h ^= b[i]; h *= 1099511628211ull; }
        return h;
    }
};
}  // namespace

gfx::MeshSet MeshBuilder::build() {
    gfx::MeshSet ms;
    ms.bounds = bounds_;
    const size_t kMaxV = 65535;
    // Big meshes (zones) are split into spatial chunks so the renderer can frustum/shadow-cull
    // each one (MeshPart::bounds); objects smaller than the threshold stay in one part per material.
    float ext = std::max(bounds_.max.x - bounds_.min.x, bounds_.max.z - bounds_.min.z);
    float cell = chunkSize > 0 && ext > chunkSize * 1.5f ? chunkSize : 0;
    for (auto& [mid, b] : buckets_) {
        size_t vc = b.pos.size() / 3;
        vc -= vc % 3;
        if (!vc) continue;
        size_t triCount = vc / 3;
        std::map<std::pair<int, int>, std::vector<unsigned>> groups;
        for (size_t t = 0; t < triCount; t++) {
            std::pair<int, int> key{0, 0};
            if (cell > 0) {
                const float* P = &b.pos[t * 9];
                float cx = (P[0] + P[3] + P[6]) / 3, cz = (P[2] + P[5] + P[8]) / 3;
                key = {(int)floorf(cx / cell), (int)floorf(cz / cell)};
            }
            groups[key].push_back((unsigned)t);
        }
        for (auto& [gk, tris] : groups) {
        size_t ti = 0;
        while (ti < tris.size()) {
            std::unordered_map<VKey, unsigned short, VKeyHash> map;
            map.reserve(std::min<size_t>(kMaxV, (tris.size() - ti) * 3));
            std::vector<VKey> verts;
            std::vector<unsigned short> idx;
            for (; ti < tris.size(); ti++) {
                size_t tri = tris[ti];
                if (verts.size() + 3 > kMaxV) break;
                for (int q = 0; q < 3; q++) {
                    size_t v = tri * 3 + q;
                    VKey k;
                    memcpy(k.p, &b.pos[v * 3], sizeof(k.p));
                    memcpy(k.n, &b.nrm[v * 3], sizeof(k.n));
                    memcpy(k.t, &b.uv[v * 2], sizeof(k.t));
                    memcpy(k.c, &b.col[v * 4], sizeof(k.c));
                    auto it = map.find(k);
                    if (it != map.end()) { idx.push_back(it->second); continue; }
                    unsigned short id = (unsigned short)verts.size();
                    map.emplace(k, id);
                    verts.push_back(k);
                    idx.push_back(id);
                }
            }
            size_t n = verts.size();
            Mesh m{};
            m.vertexCount = (int)n;
            m.triangleCount = (int)(idx.size() / 3);
            m.vertices = (float*)RL_MALLOC(n * 3 * sizeof(float));
            m.normals = (float*)RL_MALLOC(n * 3 * sizeof(float));
            m.texcoords = (float*)RL_MALLOC(n * 2 * sizeof(float));
            m.colors = (unsigned char*)RL_MALLOC(n * 4);
            m.indices = (unsigned short*)RL_MALLOC(idx.size() * sizeof(unsigned short));
            for (size_t i = 0; i < n; i++) {
                memcpy(m.vertices + i * 3, verts[i].p, 12);
                memcpy(m.normals + i * 3, verts[i].n, 12);
                memcpy(m.texcoords + i * 2, verts[i].t, 8);
                memcpy(m.colors + i * 4, verts[i].c, 4);
            }
            memcpy(m.indices, idx.data(), idx.size() * sizeof(unsigned short));
            if (generateTangents) {
                std::vector<Vector3> t1(n, Vector3{0, 0, 0}), t2(n, Vector3{0, 0, 0});
                for (size_t i = 0; i + 2 < idx.size(); i += 3) {
                    int a = idx[i], bb = idx[i + 1], c = idx[i + 2];
                    Vector3 p0 = {verts[a].p[0], verts[a].p[1], verts[a].p[2]}, p1 = {verts[bb].p[0], verts[bb].p[1], verts[bb].p[2]},
                            p2 = {verts[c].p[0], verts[c].p[1], verts[c].p[2]};
                    float s1 = verts[bb].t[0] - verts[a].t[0], s2 = verts[c].t[0] - verts[a].t[0];
                    float u1 = verts[bb].t[1] - verts[a].t[1], u2 = verts[c].t[1] - verts[a].t[1];
                    Vector3 e1 = Vector3Subtract(p1, p0), e2 = Vector3Subtract(p2, p0);
                    float det = s1 * u2 - s2 * u1;
                    if (fabsf(det) < 1e-12f) continue;
                    float r = 1.0f / det;
                    Vector3 sd = Vector3Scale(Vector3Subtract(Vector3Scale(e1, u2), Vector3Scale(e2, u1)), r);
                    Vector3 td = Vector3Scale(Vector3Subtract(Vector3Scale(e2, s1), Vector3Scale(e1, s2)), r);
                    for (int v : {a, bb, c}) { t1[v] = Vector3Add(t1[v], sd); t2[v] = Vector3Add(t2[v], td); }
                }
                m.tangents = (float*)RL_MALLOC(n * 4 * sizeof(float));
                for (size_t i = 0; i < n; i++) {
                    Vector3 nn = {verts[i].n[0], verts[i].n[1], verts[i].n[2]};
                    Vector3 t = Vector3Subtract(t1[i], Vector3Scale(nn, Vector3DotProduct(nn, t1[i])));
                    if (Vector3Length(t) < 1e-8f) {
                        Vector3 ax = fabsf(nn.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
                        t = Vector3CrossProduct(ax, nn);
                    }
                    t = Vector3Normalize(t);
                    float w = Vector3DotProduct(Vector3CrossProduct(nn, t), t2[i]) < 0 ? -1.0f : 1.0f;
                    m.tangents[i * 4 + 0] = t.x; m.tangents[i * 4 + 1] = t.y; m.tangents[i * 4 + 2] = t.z; m.tangents[i * 4 + 3] = w;
                }
            }
            UploadMesh(&m, false);
            // CPU copies are not needed after upload, except indices: DrawMesh uses
            // mesh.indices != NULL to choose glDrawElements.
            RL_FREE(m.vertices); m.vertices = nullptr;
            RL_FREE(m.normals); m.normals = nullptr;
            RL_FREE(m.texcoords); m.texcoords = nullptr;
            RL_FREE(m.colors); m.colors = nullptr;
            if (m.tangents) { RL_FREE(m.tangents); m.tangents = nullptr; }
            gfx::MeshPart part{m, mid};
            if (cell > 0) {
                BoundingBox bb = {{verts[0].p[0], verts[0].p[1], verts[0].p[2]}, {verts[0].p[0], verts[0].p[1], verts[0].p[2]}};
                for (auto& v : verts) {
                    bb.min = Vector3Min(bb.min, {v.p[0], v.p[1], v.p[2]});
                    bb.max = Vector3Max(bb.max, {v.p[0], v.p[1], v.p[2]});
                }
                part.bounds = bb;
            }
            ms.parts.push_back(part);
        }
        }
    }
    clear();
    return ms;
}

}  // namespace models
