// tex/texgen.h — procedural texture generation (CPU Image -> GPU Texture).
//
// One function per material. Each returns an RGBA8 Image (caller owns it). Most albedo maps
// are light/neutral detail maps because geometry is tinted by vertex colour (like the
// original game's MeshPhongMaterial({color, map:GR})). buildLibrary() generates all built-in
// gfx::Mat textures and registers them (mipmaps, trilinear, repeat).
#pragma once
#include "gfx/material.h"
#include "raylib.h"
#include <string>

namespace tex {

struct TexSet {      // optional extra maps for future PBR-ish rendering
    Image albedo{};
    Image normal{};  // tangent-space normal map (may be empty)
};

// --- surfaces (size = square image size in pixels; seed varies the pattern)
Image grain(int size, uint32_t seed);          // original "GR" speckle/stain map
Image brick(int size, uint32_t seed);
Image concrete(int size, uint32_t seed);
Image asphalt(int size, uint32_t seed);
Image sidewalk(int size, uint32_t seed);
Image grass(int size, uint32_t seed);
Image dirt(int size, uint32_t seed);
Image plaster(int size, uint32_t seed);
Image panelFacade(int size, uint32_t seed);    // alpha channel = lit-window mask
Image floorTiles(int size, uint32_t seed, Color a, Color b);
Image wallTiles(int size, uint32_t seed);
Image wood(int size, uint32_t seed);
Image parquet(int size, uint32_t seed);
Image rustMetal(int size, uint32_t seed);
Image paintedMetal(int size, uint32_t seed);
Image crateWood(int size, uint32_t seed);
Image fabric(int size, uint32_t seed);
Image roof(int size, uint32_t seed);
Image water(int size, uint32_t seed);
Image foliage(int size, uint32_t seed);

// height (grayscale) -> tangent-space normal map
Image normalFromHeight(const Image& height, float strength);

// --- signs & labels (text is translated with core::tr)
// Text sign like the original tex(t,bg,fg,w,h): dark border, centred bold text.
Image signImage(const std::string& text, Color bg, Color fg, int w, int h, bool border = true);
gfx::MatId signMaterial(const std::string& text, Color bg, Color fg, int w, int h, bool emissive = false, bool border = true);
// Civil-defence crate side: olive boards, stencil title, serial number.
gfx::MatId crateLabelMaterial(const std::string& title, uint32_t seed);
// Panels for shelter machinery
gfx::MatId fvuPanelMaterial();
gfx::MatId generatorPanelMaterial();
gfx::MatId blackboardMaterial(uint32_t seed);
gfx::MatId imageMaterial(const std::string& assetRel);   // material from an asset PNG (e.g. icons/apartment.png)

// Upload helper: Image -> Texture with mipmaps, trilinear, repeat. Unloads the image.
Texture2D upload(Image img, bool repeat = true);

// Generate every built-in gfx::Mat texture (call after gfx::materialsInit + core::assetsInit).
void buildLibrary();
// Free cached sign materials' textures (they live in the gfx registry).
void clearSignCache();

}  // namespace tex
