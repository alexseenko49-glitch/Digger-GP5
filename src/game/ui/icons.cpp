#include "game/ui/icons.h"
#include "game/items.h"
#include "game/placeholders.h"
#include "core/assets.h"
#include "gfx/renderer.h"
#include "models/models.h"
#include "raymath.h"
#include <map>

namespace game::ui {

struct Icon { RenderTexture2D rt{}; const Texture2D* png = nullptr; bool ok = false; };
static std::map<std::string, Icon> g_icons;

static const std::map<std::string, std::string> kPng = {
    {"ГП-5", "icons/gp5.png"}, {"ПДФ-6", "icons/pdf6.png"}, {"ГП-7", "icons/gp7.png"}, {"ДП-6М", "icons/dp6m.png"}};

bool iconIsRenderTarget(const std::string& item) {
    auto it = g_icons.find(item);
    return it != g_icons.end() && !it->second.png && it->second.ok;
}

const Texture2D* itemIcon(const std::string& item) {
    auto it = g_icons.find(item);
    if (it != g_icons.end()) {
        if (!it->second.ok) return nullptr;
        return it->second.png ? it->second.png : &it->second.rt.texture;
    }
    Icon ic;
    auto p = kPng.find(item);
    if (p != kPng.end()) ic.png = core::imageTexture(p->second);
    if (ic.png) { ic.ok = true; g_icons[item] = ic; return ic.png; }
    const gfx::MeshSet* ms = items::isFurniture(item) ? models::furnitureModel(item) : game::gameItemModel(item);
    if (!ms || ms->empty()) { g_icons[item] = ic; return nullptr; }
    ic.rt = LoadRenderTexture(128, 128);
    SetTextureFilter(ic.rt.texture, TEXTURE_FILTER_BILINEAR);
    BoundingBox b = ms->bounds;
    Vector3 c = Vector3Scale(Vector3Add(b.min, b.max), 0.5f);
    float r = Vector3Length(Vector3Subtract(b.max, b.min)) * 0.5f + 0.01f;
    Camera3D cam{};
    cam.position = Vector3Add(c, Vector3Scale(Vector3Normalize({0.9f, 0.7f, 1.3f}), r * 2.9f));
    cam.target = c;
    cam.up = {0, 1, 0};
    cam.fovy = 40;
    cam.projection = CAMERA_PERSPECTIVE;
    gfx::LightEnv env;
    env.sunDir = {0.5f, 0.9f, 0.6f};
    env.sunIntensity = 1.2f;
    env.ambientIntensity = 0.9f;
    env.fogDensity = 0;
    env.drawSky = false;
    gfx::renderer().renderStandalone(*ms, MatrixIdentity(), cam, env, ic.rt, Color{0, 0, 0, 0});
    ic.ok = true;
    g_icons[item] = ic;
    return &g_icons[item].rt.texture;
}

void unloadIcons() {
    for (auto& [k, ic] : g_icons) if (!ic.png && ic.rt.id) UnloadRenderTexture(ic.rt);
    g_icons.clear();
}

}  // namespace game::ui
