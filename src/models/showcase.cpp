// Model line-ups for close-up inspection (model viewer / screenshot scene). See models.h.
#include "models/models.h"
#include "models/detail.h"

namespace models {
using gfx::Mat;

static void ground(MeshBuilder& mb, float w, float d, gfx::Mat m = gfx::Mat::Asphalt) {
    mb.mat(m);
    bool o = mb.worldUV(true);
    mb.box({0, -0.05f, 0}, {w, 0.1f, d}, WHITE);
    mb.worldUV(o);
}

bool showcase(MeshBuilder& mb, const std::string& what) {
    auto at = [&](float x, float z, float ry, const std::function<void()>& f) {
        mb.push(); mb.translate(x, 0, z); mb.rotateY(ry); f(); mb.pop();
    };
    if (what == "block" || what == "block9") {
        ground(mb, 60, 60, Mat::Grass);
        at(0, 0, 0, [&] { panelBlock(mb, 18, 16, 10, hex(0xd9cdb8), true, what == "block9" ? 1 : 2); });
    } else if (what == "shop") {
        ground(mb, 40, 30, Mat::Sidewalk);
        at(0, 0, 0, [&] { shopBuilding(mb, "БТА", hex(0x4a6a8a), hex(0x5a7a9a), 100); });
    } else if (what == "garage") {
        ground(mb, 30, 20, Mat::Dirt);
        for (int i = 0; i < 3; i++) at(-6 + i * 6.0f, 0, 0, [&] { garage(mb, hex(0x8a8a7a + i * 0x080808), hex(i == 1 ? 0x3a5a6a : 0x6a3a2a)); });
    } else if (what == "entrance") {
        ground(mb, 20, 20, Mat::Grass);
        at(0, 0, 0, [&] { shelterEntrance(mb, 5.5f, 2.8f, hex(0x7b6a5a)); });
    } else {
        return false;
    }
    return true;
}

}  // namespace models
