#include "game/zone_builder.h"
#include <functional>
#include "models/models.h"

namespace game {

BoundingBox ZoneBuilder::bxc(float w, float h, float d, Color c, float x, float y, float z, gfx::MatId mat) {
    mb.mat(mat);
    mb.box({x, y, z}, {w, h, d}, c);
    return boxAt(x, y, z, w, h, d);
}
BoundingBox ZoneBuilder::bx(float w, float h, float d, unsigned color, float x, float y, float z, gfx::MatId mat) {
    return bxc(w, h, d, models::hex(color), x, y, z, mat);
}
BoundingBox ZoneBuilder::label(float w, float h, float d, float x, float y, float z, gfx::MatId mat) {
    mb.mat(mat);
    mb.boxLabel({x, y, z}, {w, h, d}, WHITE);
    return boxAt(x, y, z, w, h, d);
}
int ZoneBuilder::wl(const BoundingBox& b) { return w_.addRect(zone_, {b.min.x, b.max.x, b.min.z, b.max.z}); }
int ZoneBuilder::rect(float x0, float x1, float z0, float z1) { return w_.addRect(zone_, {x0, x1, z0, z1}); }
int ZoneBuilder::ac(const BoundingBox& b, const std::string& hint, std::function<void()> fn) {
    return w_.addInteract(zone_, b, hint, std::move(fn));
}

void ZoneBuilder::roomShell(float cx, float cz, float y, float w, float d, float hh, unsigned wc, unsigned fc, gfx::MatId wallMat, gfx::MatId floorMat) {
    Zone* z = w_.zone(zone_);
    if (z) z->bounds = {cx - w / 2, cx + w / 2, cz - d / 2, cz + d / 2};
    bx(w, 0.2f, d, fc, cx, y - 0.1f, cz, floorMat);
    bx(w, 0.2f, d, wc, cx, y + hh + 0.1f, cz, (gfx::MatId)gfx::Mat::Plaster);
    bx(w, hh, 0.4f, wc, cx, y + hh / 2, cz - d / 2, wallMat);
    bx(w, hh, 0.4f, wc, cx, y + hh / 2, cz + d / 2, wallMat);
    bx(0.4f, hh, d, wc, cx - w / 2, y + hh / 2, cz, wallMat);
    bx(0.4f, hh, d, wc, cx + w / 2, y + hh / 2, cz, wallMat);
}

void ZoneBuilder::light(Vector3 p, Vector3 color, float intensity, float range) {
    Zone* z = w_.zone(zone_);
    if (z) z->lights.push_back({p, color, intensity, range});
}

void ZoneBuilder::finish() {
    Zone* z = w_.zone(zone_);
    if (!z || mb.empty()) return;
    gfx::MeshSet ms = mb.build();
    for (auto& p : ms.parts) z->mesh.parts.push_back(p);
    z->mesh.bounds = ms.bounds;
}

}  // namespace game
