// game/zone_builder.h — helpers mirroring the original's bx()/wl()/ac()/room() for laying out zones.
#pragma once
#include "game/world.h"
#include "models/mesh_builder.h"
#include <functional>
#include <string>

namespace game {

class ZoneBuilder {
public:
    ZoneBuilder(World& w, const std::string& zone) : w_(w), zone_(zone) {}
    models::MeshBuilder mb;

    // centred box (original bx(w,h,d,c,x,y,z)); returns its bounds
    BoundingBox bx(float w, float h, float d, unsigned color, float x, float y, float z, gfx::MatId mat = (gfx::MatId)gfx::Mat::Grain);
    BoundingBox bxc(float w, float h, float d, Color color, float x, float y, float z, gfx::MatId mat = (gfx::MatId)gfx::Mat::Grain);
    // label box: texture mapped once per face
    BoundingBox label(float w, float h, float d, float x, float y, float z, gfx::MatId mat);
    // add collision rect from a box footprint (original wl())
    int wl(const BoundingBox& b);
    int rect(float x0, float x1, float z0, float z1);
    // interactable (original ac())
    int ac(const BoundingBox& b, const std::string& hint, std::function<void()> fn);
    // room shell: floor, ceiling, 4 walls (original room()); sets zone bounds
    void roomShell(float cx, float cz, float y, float w, float d, float h, unsigned wallColor, unsigned floorColor,
                   gfx::MatId wallMat = (gfx::MatId)gfx::Mat::Plaster, gfx::MatId floorMat = (gfx::MatId)gfx::Mat::Grain);
    void light(Vector3 p, Vector3 color, float intensity, float range);

    // build the static mesh into the zone (appends if called repeatedly)
    void finish();

    World& world() { return w_; }
    const std::string& zone() const { return zone_; }

private:
    World& w_;
    std::string zone_;
};

inline BoundingBox boxAt(float x, float y, float z, float w, float h, float d) {
    return {{x - w / 2, y - h / 2, z - d / 2}, {x + w / 2, y + h / 2, z + d / 2}};
}

}  // namespace game
