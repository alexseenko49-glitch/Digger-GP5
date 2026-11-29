// models/mesh_builder.h — CPU geometry builder with a transform stack and per-material buckets.
//
// All primitives are emitted in the local space of the current transform (push/pop/translate/
// rotate/scale) with the current material (mat()). build() uploads one GPU mesh per material
// (non-indexed triangles: position, normal, texcoord, colour) and returns a gfx::MeshSet.
// Primitive conventions follow three.js (the original engine) to ease porting:
//   box(center, size)            — axis-aligned in local space
//   cylinder(center, rTop, rBottom, h, ...) — axis = local Y, centred
//   sphere(center, r, ...)       — use scale() for ellipsoids
//   torus(center, R, tube, ...)  — ring in the local XY plane (axis = Z), optional arc
#pragma once
#include "gfx/meshset.h"
#include "raylib.h"
#include <map>
#include <vector>

namespace models {

class MeshBuilder {
public:
    MeshBuilder();

    // --- transform stack
    void push();
    void pop();
    void translate(float x, float y, float z);
    void rotateX(float rad);
    void rotateY(float rad);
    void rotateZ(float rad);
    void scale(float x, float y, float z);
    void scale(float s) { scale(s, s, s); }
    void setTransform(const Matrix& m) { cur_ = m; }
    const Matrix& transform() const { return cur_; }

    // --- state
    void mat(gfx::Mat m) { mat_ = (gfx::MatId)m; }
    void mat(gfx::MatId m) { mat_ = m; }
    gfx::MatId currentMat() const { return mat_; }
    // UV density override (repeats per metre); <= 0 uses the material's uvScale.
    void uvDensity(float d) { uvDensity_ = d; }

    // --- primitives
    void box(Vector3 c, Vector3 size, Color col);
    void box(float cx, float cy, float cz, float w, float h, float d, Color col) { box({cx, cy, cz}, {w, h, d}, col); }
    // box with its bottom at y (like the original "bb" helper)
    void boxOnGround(float cx, float y, float cz, float w, float h, float d, Color col) { box({cx, y + h / 2, cz}, {w, h, d}, col); }
    // box whose faces map the full texture once (labels, screens): front (+Z) and back get uv 0..1
    void boxLabel(Vector3 c, Vector3 size, Color col);
    void cylinder(Vector3 c, float rTop, float rBottom, float h, Color col, int seg = 12, bool caps = true);
    void cone(Vector3 c, float r, float h, Color col, int seg = 12) { cylinder(c, 0.0f, r, h, col, seg, true); }
    void sphere(Vector3 c, float r, Color col, int rings = 8, int seg = 12);
    // partial sphere (three.js thetaStart/thetaLength: polar range from the top)
    void sphereCap(Vector3 c, float r, Color col, float thetaStart, float thetaLength, int rings = 6, int seg = 12);
    void torus(Vector3 c, float R, float tube, Color col, int radialSeg = 8, int tubularSeg = 16, float arc = 6.2831853f);
    void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col);       // CCW seen from the front
    void quadUV(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, Vector2 uv0, Vector2 uv1);
    void triangle(Vector3 a, Vector3 b, Vector3 c, Color col);
    // horizontal plane at local y (facing +Y), size w x d, tiled by material uvScale
    void plane(float cx, float y, float cz, float w, float d, Color col);

    // tube along a polyline (radius r)
    void tube(const std::vector<Vector3>& pts, float r, Color col, int sides = 8);

    bool empty() const;
    size_t vertexCount() const;
    BoundingBox bounds() const { return bounds_; }

    // Upload to GPU. Clears the builder.
    gfx::MeshSet build();
    void clear();

private:
    struct Bucket {
        std::vector<float> pos, nrm, uv;
        std::vector<unsigned char> col;
    };
    Bucket& bucket() { return buckets_[mat_]; }
    void emit(const Vector3& p, const Vector3& n, Vector2 uv, Color c);
    void emitTri(Vector3 a, Vector3 b, Vector3 c, Vector2 ua, Vector2 ub, Vector2 uc, Color col);
    float density() const;
    Vector3 xfP(Vector3 p) const;
    Vector3 xfN(Vector3 n) const;

    std::map<gfx::MatId, Bucket> buckets_;
    std::vector<Matrix> stack_;
    Matrix cur_;
    Matrix nrm_;
    bool nrmDirty_ = true;
    gfx::MatId mat_ = 0;
    float uvDensity_ = 0;
    BoundingBox bounds_;
    bool hasBounds_ = false;
};

// Shorthand colour from 0xRRGGBB (three.js style hex)
inline Color hex(unsigned int rgb, unsigned char a = 255) {
    return Color{(unsigned char)((rgb >> 16) & 255), (unsigned char)((rgb >> 8) & 255), (unsigned char)(rgb & 255), a};
}

}  // namespace models
