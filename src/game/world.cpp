#include "game/world.h"
#include <functional>
#include "raymath.h"
#include <algorithm>

namespace game {

Zone& World::addZone(const std::string& id, Rect2 b, float y, ZoneKind kind) {
    Zone& z = zones_[id];
    z.id = id;
    z.bounds = b;
    z.y = y;
    z.kind = kind;
    return z;
}

Zone* World::zone(const std::string& id) {
    auto it = zones_.find(id);
    return it == zones_.end() ? nullptr : &it->second;
}
const Zone* World::zone(const std::string& id) const {
    auto it = zones_.find(id);
    return it == zones_.end() ? nullptr : &it->second;
}

int World::addRect(const std::string& zid, Rect2 r) {
    Zone* z = zone(zid);
    if (!z) return 0;
    r.id = nextId_++;
    z->rects.push_back(r);
    return r.id;
}
void World::setRect(const std::string& zid, int id, Rect2 r) {
    Zone* z = zone(zid);
    if (!z) return;
    for (auto& q : z->rects) if (q.id == id) { r.id = id; q = r; return; }
}
void World::removeRect(const std::string& zid, int id) {
    Zone* z = zone(zid);
    if (!z) return;
    z->rects.erase(std::remove_if(z->rects.begin(), z->rects.end(), [&](const Rect2& r) { return r.id == id; }), z->rects.end());
}

bool World::blocked(const std::string& zid, float x, float z, float pad) const {
    const Zone* q = zone(zid);
    if (!q) return true;
    const Rect2& B = q->bounds;
    if (x < B.x0 + pad || x > B.x1 - pad || z < B.z0 + pad || z > B.z1 - pad) return true;
    for (auto& r : q->rects)
        if (x > r.x0 - pad && x < r.x1 + pad && z > r.z0 - pad && z < r.z1 + pad) return true;
    return false;
}

int World::addInteract(const std::string& zone, BoundingBox box, const std::string& hint, std::function<void()> fn) {
    Interactable a;
    a.id = nextId_++;
    a.zone = zone;
    a.box = box;
    a.hint = hint;
    a.fn = std::move(fn);
    acts_.push_back(std::move(a));
    return acts_.back().id;
}
Interactable* World::interact(int id) {
    for (auto& a : acts_) if (a.id == id) return &a;
    return nullptr;
}
void World::removeInteract(int id) {
    for (auto& a : acts_) if (a.id == id) { a.active = false; a.fn = nullptr; }
}

Interactable* World::raycast(const std::string& zone, Ray ray, float maxDist, float* outDist) {
    Interactable* best = nullptr;
    float bd = maxDist;
    for (auto& a : acts_) {
        if (!a.active || a.zone != zone) continue;
        RayCollision rc = GetRayCollisionBox(ray, a.box);
        if (rc.hit && rc.distance < bd) { bd = rc.distance; best = &a; }
    }
    if (outDist) *outDist = bd;
    return best;
}

int World::addProp(const std::string& zone, const gfx::MeshSet* mesh, Matrix xf) {
    Prop p;
    p.id = nextId_++;
    p.zone = zone;
    p.mesh = mesh;
    p.xf = xf;
    props_.push_back(p);
    return p.id;
}
Prop* World::prop(int id) {
    for (auto& p : props_) if (p.id == id) return &p;
    return nullptr;
}
void World::removeProp(int id) {
    props_.erase(std::remove_if(props_.begin(), props_.end(), [&](const Prop& p) { return p.id == id; }), props_.end());
}

const gfx::MeshSet* World::own(gfx::MeshSet&& ms) {
    owned_.push_back(std::make_unique<gfx::MeshSet>(std::move(ms)));
    return owned_.back().get();
}

void World::clear() {
    for (auto& [k, z] : zones_) z.mesh.unload();
    zones_.clear();
    acts_.clear();
    props_.clear();
    for (auto& m : owned_) m->unload();
    owned_.clear();
}

}  // namespace game
