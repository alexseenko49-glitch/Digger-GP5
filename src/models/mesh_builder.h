// models/mesh_builder.h — CPU geometry builder with a transform stack and per-material buckets.
//
// All primitives are emitted in the local space of the current transform (push/pop/translate/
// rotate/scale) with the current material (mat()). build() welds identical vertices, generates
// per-vertex tangents (xyz + handedness w, from the UVs) and uploads one INDEXED GPU mesh per
// material (chunks of <= 65535 vertices; mesh.indices stays allocated so raylib's DrawMesh keeps
// using glDrawElements) and returns a gfx::MeshSet.
//
// Primitive conventions follow three.js (the original engine) to ease porting:
//   box(center, size)            — axis-aligned in local space
//   cylinder(center, rTop, rBottom, h, ...) — axis = local Y, centred
//   sphere(center, r, ...)       — use scale() for ellipsoids
//   torus(center, R, tube, ...)  — ring in the local XY plane (axis = Z), optional arc
// Higher-level shapes (normals: crease-angle smoothing, i.e. smooth where faces meet at less than
// `crease` degrees, hard otherwise; UVs: arc-length × texel density so textures never stretch):
//   bevelBox    — box with chamfered edges (catches highlights; 44 triangles)
//   lathe       — surface of revolution from an (r, y) profile (wheels, lamps, bottles, barrels)
//   extrude     — 2D polygon (XY, any simple polygon incl. concave) extruded along Z, optional chamfer
//   surface     — generic grid of points (rings × columns), the core of lathe/loft/pipe
//   loft        — rings of equal point count connected in order (car bodies, organic shapes)
//   pipe        — smooth tube along a polyline with rounded bends (parallel-transport frames)
// worldUV(true): planar UVs from WORLD position projected on the dominant axis of each face
// (architecture: adjacent pieces line up and texel density is identical everywhere).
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
    void translate(Vector3 v) { translate(v.x, v.y, v.z); }
    void rotateX(float rad);
    void rotateY(float rad);
    void rotateZ(float rad);
    void scale(float x, float y, float z);
    void scale(float s) { scale(s, s, s); }
    void setTransform(const Matrix& m) { cur_ = m; nrmDirty_ = true; }
    const Matrix& transform() const { return cur_; }

    // --- state
    void mat(gfx::Mat m) { mat_ = (gfx::MatId)m; }
    void mat(gfx::MatId m) { mat_ = m; }
    gfx::MatId currentMat() const { return mat_; }
    // UV density override (repeats per metre); <= 0 uses the material's uvScale.
    void uvDensity(float d) { uvDensity_ = d; }
    // Planar world-space UVs (see header comment). Returns the previous value.
    bool worldUV(bool on) { bool o = worldUV_; worldUV_ = on; return o; }

    // --- primitives
    void box(Vector3 c, Vector3 size, Color col);
    void box(float cx, float cy, float cz, float w, float h, float d, Color col) { box({cx, cy, cz}, {w, h, d}, col); }
    // box with its bottom at y (like the original "bb" helper)
    void boxOnGround(float cx, float y, float cz, float w, float h, float d, Color col) { box({cx, y + h / 2, cz}, {w, h, d}, col); }
    // box whose faces map the full texture once (labels, screens): front (+Z) and back get uv 0..1
    void boxLabel(Vector3 c, Vector3 size, Color col);
    // box with chamfered edges/corners (bevel = chamfer width, clamped to the half size)
    void bevelBox(Vector3 c, Vector3 size, float bevel, Color col);
    // box with only selected faces (+X,-X,+Y,-Y,+Z,-Z bit flags 1,2,4,8,16,32) — hidden faces skipped
    void boxFaces(Vector3 c, Vector3 size, unsigned faces, Color col);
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

    // tube along a polyline (radius r) — smooth joints (same as pipe() without caps)
    void tube(const std::vector<Vector3>& pts, float r, Color col, int sides = 8);

    // --- higher-level shapes
    // Generic surface: grid[i][j], i = row (v direction), j = column (u direction).
    // closedU joins the last column to the first. Faces are wound so that, for a grid whose
    // columns go counter-clockwise when looking down the row direction, normals point outward.
    // flip reverses the winding. crease in degrees (0 = flat shading, 180 = fully smooth).
    void surface(const std::vector<std::vector<Vector3>>& grid, Color col, bool closedU, float crease = 50, bool flip = false);
    // same with a per-vertex colour grid (fake AO / colour variation)
    void surface(const std::vector<std::vector<Vector3>>& grid, const std::vector<std::vector<Color>>& cols, bool closedU, float crease = 50, bool flip = false);
    // Revolve profile points (x = radius, y = height) around local Y over `arc` radians.
    // Profile ordered bottom -> top gives outward normals. Radius 0 points close the shape.
    void lathe(const std::vector<Vector2>& profile, Color col, int seg = 16, float crease = 50, float arc = 6.2831853f, float arcStart = 0);
    // Extrude a simple polygon (XY plane, either winding) from z0 to z1 with caps.
    // bevel > 0 chamfers both cap edges. crease controls smoothing of the side walls.
    void extrude(const std::vector<Vector2>& poly, float z0, float z1, Color col, float bevel = 0, float crease = 35, bool caps = true);
    // Connect rings (equal point counts) in order. Rings counter-clockwise when looking along
    // the loft direction give outward normals. Caps triangulate the first/last ring (planar-ish).
    void loft(const std::vector<std::vector<Vector3>>& rings, Color col, bool closed = true, float crease = 50, bool capStart = false, bool capEnd = false);
    // Smooth tube through points; bends are rounded with `bendR` (0 = sharp mitre-free joints).
    void pipe(const std::vector<Vector3>& pts, float r, Color col, int sides = 10, bool caps = true, float bendR = 0);
    // tapered tube: one radius per point (branches, limbs, horns); optional per-point colours
    void pipeTapered(const std::vector<Vector3>& pts, const std::vector<float>& radii, Color col, int sides = 8, bool caps = true,
                     const std::vector<Color>* cols = nullptr);
    // Flat polygon (XY plane at z, facing +Z; any simple polygon), planar UVs.
    void polygon(const std::vector<Vector2>& poly, float z, Color col, bool facePlusZ = true);

    bool empty() const;
    size_t vertexCount() const;
    size_t triangleCount() const { return vertexCount() / 3; }
    BoundingBox bounds() const { return bounds_; }

    // Upload to GPU. Clears the builder.
    gfx::MeshSet build();
    void clear();

    // Tangent generation in build() (default on; ~16 bytes/vertex extra on the GPU).
    static bool generateTangents;
    // Spatial chunking in build(): meshes wider than 1.5 x chunkSize (XZ) are split into
    // chunkSize grid cells, each part getting MeshPart::bounds for culling. 0 disables.
    static float chunkSize;

    // Ear-clipping triangulation of a simple polygon; returns index triples. Public for tools.
    static std::vector<int> triangulate(const std::vector<Vector2>& poly);

private:
    struct Bucket {
        std::vector<float> pos, nrm, uv;
        std::vector<unsigned char> col;
    };
    Bucket& bucket() { return buckets_[mat_]; }
    void emit(const Vector3& p, const Vector3& n, Vector2 uv, Color c);
    void emitTri(Vector3 a, Vector3 b, Vector3 c, Vector2 ua, Vector2 ub, Vector2 uc, Color col);
    // world-space triangle with explicit world normals (used by surface())
    void emitTriW(const Vector3* p, const Vector3* n, const Vector2* uv, const Color* col);
    void pipeImpl(const std::vector<Vector3>& pts, const std::vector<float>* radii, float r, Color col, int sides, bool caps, float bendR,
                  const std::vector<Color>* cols);
    void surfaceImpl(const std::vector<std::vector<Vector3>>& grid, const std::vector<std::vector<Color>>* cols, Color col, bool closedU, float crease, bool flip);
    Vector2 worldPlanarUV(const Vector3& wp, const Vector3& wn) const;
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
    bool worldUV_ = false;
    BoundingBox bounds_;
    bool hasBounds_ = false;
};

// Shorthand colour from 0xRRGGBB (three.js style hex)
inline Color hex(unsigned int rgb, unsigned char a = 255) {
    return Color{(unsigned char)((rgb >> 16) & 255), (unsigned char)((rgb >> 8) & 255), (unsigned char)(rgb & 255), a};
}
// Multiply a colour's RGB by k (clamped), keeping alpha.
inline Color shade(Color c, float k) {
    auto f = [k](unsigned char v) { float r = v * k; return (unsigned char)(r > 255 ? 255 : r < 0 ? 0 : r); };
    return Color{f(c.r), f(c.g), f(c.b), c.a};
}
inline Color mixc(Color a, Color b, float t) {
    return Color{(unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t), (unsigned char)(a.b + (b.b - a.b) * t),
                 (unsigned char)(a.a + (b.a - a.a) * t)};
}

}  // namespace models
