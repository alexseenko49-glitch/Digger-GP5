#include "gfx/material.h"
#include <vector>

namespace gfx {

static std::vector<MaterialDesc> g_mats;
static Texture2D g_white{};

Texture2D whiteTexture() { return g_white; }

void materialsInit() {
    if (!g_white.id) {
        Image img = GenImageColor(4, 4, WHITE);
        g_white = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    g_mats.assign((size_t)Mat::Count, MaterialDesc{});
    material(Mat::Glass).transparent = true;
    material(Mat::Glass).specular = 0.8f;
    material(Mat::Glass).shininess = 90;
    material(Mat::Emissive).unlit = true;
    material(Mat::Water).specular = 0.9f;
    material(Mat::Water).shininess = 120;
}

void materialsShutdown() {
    for (auto& m : g_mats) {
        if (m.albedo.id && m.albedo.id != g_white.id) UnloadTexture(m.albedo);
        if (m.normal.id) UnloadTexture(m.normal);
    }
    g_mats.clear();
    if (g_white.id) UnloadTexture(g_white);
    g_white = {};
}

MatId addMaterial(const MaterialDesc& d) {
    g_mats.push_back(d);
    return (MatId)(g_mats.size() - 1);
}

MaterialDesc& material(MatId id) {
    if (id >= g_mats.size()) return g_mats[0];
    return g_mats[id];
}

void setMaterial(Mat m, const MaterialDesc& d) {
    MaterialDesc& dst = g_mats[(size_t)m];
    if (dst.albedo.id && dst.albedo.id != d.albedo.id && dst.albedo.id != g_white.id) UnloadTexture(dst.albedo);
    dst = d;
}

int materialCount() { return (int)g_mats.size(); }

}  // namespace gfx
