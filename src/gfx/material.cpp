#include "gfx/material.h"
#include <cmath>
#include <vector>

namespace gfx {

static std::vector<MaterialDesc> g_mats;
static Texture2D g_white{}, g_flatN{}, g_orm{};

Texture2D whiteTexture() { return g_white; }
Texture2D flatNormalTexture() { return g_flatN; }
Texture2D defaultOrmTexture() { return g_orm; }
static Texture2D g_macroTex{};
void setMacroTexture(Texture2D t) { g_macroTex = t; }
Texture2D macroTexture() { return g_macroTex.id ? g_macroTex : g_white; }

float materialRoughness(const MaterialDesc& d) {
    if (d.roughness >= 0) return d.roughness < 0.03f ? 0.03f : (d.roughness > 1 ? 1 : d.roughness);
    // Blinn exponent -> GGX roughness (alpha = sqrt(2/(n+2)), perceptual = sqrt(alpha))
    float a = sqrtf(2.0f / (d.shininess + 2.0f));
    float r = sqrtf(a);
    return r < 0.08f ? 0.08f : (r > 1 ? 1 : r);
}

void materialsInit() {
    if (!g_white.id) {
        Image img = GenImageColor(4, 4, WHITE);
        g_white = LoadTextureFromImage(img);
        UnloadImage(img);
        img = GenImageColor(4, 4, Color{128, 128, 255, 255});
        g_flatN = LoadTextureFromImage(img);
        UnloadImage(img);
        img = GenImageColor(4, 4, WHITE);
        g_orm = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    g_mats.assign((size_t)Mat::Count, MaterialDesc{});
    material(Mat::Glass).transparent = true;
    material(Mat::Glass).specular = 0.8f;
    material(Mat::Glass).shininess = 90;
    material(Mat::Glass).roughness = 0.05f;
    material(Mat::Glass).castsShadow = false;
    material(Mat::Emissive).unlit = true;
    material(Mat::Water).specular = 0.9f;
    material(Mat::Water).shininess = 120;
    material(Mat::Water).roughness = 0.06f;
    material(Mat::Water).castsShadow = false;
    material(Mat::Emissive).castsShadow = false;
    material(Mat::RustMetal).metallic = 0.6f;
    material(Mat::PaintedMetal).metallic = 0.0f;
    for (Mat m : {Mat::Asphalt, Mat::Sidewalk, Mat::Concrete, Mat::Tiles, Mat::Roof, Mat::Dirt, Mat::Grain}) material(m).wetable = true;
}

void materialsShutdown() {
    for (auto& m : g_mats) {
        if (m.albedo.id && m.albedo.id != g_white.id) UnloadTexture(m.albedo);
        if (m.normal.id && m.normal.id != g_flatN.id) UnloadTexture(m.normal);
        if (m.orm.id && m.orm.id != g_orm.id && m.orm.id != m.albedo.id) UnloadTexture(m.orm);
    }
    g_mats.clear();
    if (g_white.id) UnloadTexture(g_white);
    g_white = {};
    if (g_flatN.id) UnloadTexture(g_flatN);
    if (g_orm.id) UnloadTexture(g_orm);
    g_flatN = {}; g_orm = {};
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
    if (dst.normal.id && dst.normal.id != d.normal.id && dst.normal.id != g_flatN.id) UnloadTexture(dst.normal);
    if (dst.orm.id && dst.orm.id != d.orm.id && dst.orm.id != g_orm.id) UnloadTexture(dst.orm);
    dst = d;
}

int materialCount() { return (int)g_mats.size(); }

}  // namespace gfx
