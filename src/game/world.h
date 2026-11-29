// game/world.h — zones (city, interiors, shelters), 2D collision, interactables and props.
//
// Like the original, the world is a set of zones placed at different coordinates:
//   "out"   — the city at y = 0 (400 x 400 m)
//   interiors ("ap", "sw", "bta", "lam", "chet", "meb", "hosp") — rooms at y = 300
//   shelters ("s0".."s4") — underground at y = -50, under their surface entrances
// Only the current zone is drawn and collided against. Collision is 2D: axis-aligned rects
// on the XZ plane (player radius 0.4), plus the zone bounds.
#pragma once
#include "gfx/lighting.h"
#include "gfx/meshset.h"
#include "raylib.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace game {

enum class ZoneKind { Out, In, Dark };

struct Rect2 {
    float x0, x1, z0, z1;
    int id = 0;
};

struct Zone {
    std::string id;
    Rect2 bounds{};
    std::vector<Rect2> rects;
    float y = 0;
    ZoneKind kind = ZoneKind::In;
    bool lit = false;                                   // shelters: generator light switched on
    std::function<float(float x, float z)> heightFn;    // optional floor height offset (stairs)
    gfx::MeshSet mesh;                                  // static geometry
    std::vector<gfx::PointLight> lights;                // static lights (interiors / lit shelter)
    Color ambientTint{255, 230, 200, 255};
    int shelter = -1;                                   // index into Game::shelters for "sN"
};

struct Interactable {
    int id = 0;
    std::string zone;
    BoundingBox box{};
    std::string hint;
    std::function<void()> fn;
    bool active = true;
    bool exitLadder = false;   // shelter exit (special hint while welded)
};

struct Prop {
    int id = 0;
    std::string zone;
    const gfx::MeshSet* mesh = nullptr;
    Matrix xf{};
    Color tint{255, 255, 255, 255};
    bool visible = true;
    // simple animation: falling (removed bars) / lid opening
    float fallT = -1;
    Vector3 pos{};
    float lidAngle = 0, lidTarget = 0;
    bool isLid = false;
};

class World {
public:
    Zone& addZone(const std::string& id, Rect2 bounds, float y, ZoneKind kind);
    Zone* zone(const std::string& id);
    const Zone* zone(const std::string& id) const;
    std::map<std::string, Zone>& zones() { return zones_; }

    int addRect(const std::string& zone, Rect2 r);       // returns rect id
    void setRect(const std::string& zone, int id, Rect2 r);
    void removeRect(const std::string& zone, int id);
    bool blocked(const std::string& zone, float x, float z, float pad = 0.4f) const;

    int addInteract(const std::string& zone, BoundingBox box, const std::string& hint, std::function<void()> fn);
    Interactable* interact(int id);
    void removeInteract(int id);
    // nearest active interactable hit by the ray within maxDist in the zone
    Interactable* raycast(const std::string& zone, Ray ray, float maxDist, float* outDist = nullptr);
    std::vector<Interactable>& interactables() { return acts_; }

    int addProp(const std::string& zone, const gfx::MeshSet* mesh, Matrix xf);
    Prop* prop(int id);
    void removeProp(int id);
    std::vector<Prop>& props() { return props_; }

    // keeps per-instance meshes alive (e.g. a crate lid built with a unique label)
    const gfx::MeshSet* own(gfx::MeshSet&& ms);

    void clear();

private:
    std::map<std::string, Zone> zones_;
    std::vector<Interactable> acts_;
    std::vector<Prop> props_;
    std::vector<std::unique_ptr<gfx::MeshSet>> owned_;
    int nextId_ = 1;
};

}  // namespace game
