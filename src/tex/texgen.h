// tex/texgen.h — procedural PBR texture generation (CPU) and the material library.
//
// Every surface is synthesised into a float tex::Surface (albedo, height, roughness, metallic,
// AO) and baked into three RGBA8 maps following the gfx material slot contract
// (src/gfx/README.md): albedo (+alpha), tangent-space normal (+height in A), ORM.
// buildLibrary() generates all built-in gfx::Mat textures plus the extra tex::Surf materials,
// multithreaded, with mipmaps + trilinear + anisotropic filtering.
#pragma once
#include "gfx/material.h"
#include "raylib.h"
#include <string>

namespace tex {

struct Surface;

// --- generators (paint into a Surface; tileable; seed varies the pattern) -----------------
void genGrain(Surface& s, uint32_t seed);
void genBrick(Surface& s, uint32_t seed);          // red clay brick, multi-row bond, 2 m tile
void genSilicateBrick(Surface& s, uint32_t seed);  // white silicate brick (khrushchyovka)
void genConcrete(Surface& s, uint32_t seed);       // neutral, tinted by vertex colour
void genPlaster(Surface& s, uint32_t seed);        // neutral, tinted by vertex colour
void genPanelFacade(Surface& s, uint32_t seed);    // alpha = lit-window mask
void genRoof(Surface& s, uint32_t seed);
void genShelterWall(Surface& s, uint32_t seed);    // green oil paint below, whitewash above (4 m)
void genShelterWallBlue(Surface& s, uint32_t seed);
void genShelterFloor(Surface& s, uint32_t seed);   // dirty screed with puddles
void genAsphalt(Surface& s, uint32_t seed);
void genSidewalk(Surface& s, uint32_t seed);
void genGrass(Surface& s, uint32_t seed);
void genDirt(Surface& s, uint32_t seed);
void genFloorTiles(Surface& s, uint32_t seed, unsigned colA, unsigned colB);
void genWallTiles(Surface& s, uint32_t seed);
void genWater(Surface& s, uint32_t seed);
void genLinoleum(Surface& s, uint32_t seed);
void genRoadPaint(Surface& s, uint32_t seed);
void genWood(Surface& s, uint32_t seed);
void genParquet(Surface& s, uint32_t seed);        // herringbone oak
void genRustMetal(Surface& s, uint32_t seed);
void genPaintedMetal(Surface& s, uint32_t seed);   // neutral, tinted
void genCrateWood(Surface& s, uint32_t seed);
void genFabric(Surface& s, uint32_t seed);         // neutral, tinted
void genFoliage(Surface& s, uint32_t seed);
void genCarPaint(Surface& s, uint32_t seed);       // neutral, tinted
void genGlass(Surface& s, uint32_t seed);
void genCardboard(Surface& s, uint32_t seed);
void genRubber(Surface& s, uint32_t seed);         // neutral, tinted
void genWallpaper(Surface& s, uint32_t seed);      // light, tinted
void genGalvanized(Surface& s, uint32_t seed);

// --- extra materials (registered as dynamic gfx materials by buildLibrary) ---------------
// Use with WHITE vertex colour unless noted "tinted".
enum class Surf : int {
    SilicateBrick = 0,  // white silicate brick, uvScale 0.5
    ShelterWall,        // green oil paint 0..1.6 m + whitewash; uvScale 0.25 => v spans a 4 m wall top->bottom
    ShelterWallBlue,    // same with blue-grey paint
    ShelterFloor,       // dirty concrete floor with glossy puddles, uvScale 0.25
    CarPaint,           // tinted: glossy enamel with scratches / rust blisters, uvScale 1
    Cardboard,          // uvScale 2
    Rubber,             // tinted: gas-mask rubber, uvScale 4
    Linoleum,           // brown parquet-print linoleum, uvScale 0.5
    Wallpaper,          // tinted (light): Soviet floral wallpaper, uvScale 1/3
    Galvanized,         // galvanised steel sheet, uvScale 0.5
    RoadPaint,          // worn white road marking paint, uvScale 0.5
    Count
};
gfx::MatId mat(Surf s);     // valid after buildLibrary(); gfx::Mat::Plain before

// Low-frequency tileable macro-variation texture (256², R/G/B = noise at 3 scales ~[0,1],
// A = voronoi patches) for the renderer to break visible tiling (sample at world-space
// uv * 0.05..0.2 and modulate albedo/roughness). Valid after buildLibrary().
Texture2D macroTexture();

// --- decals: transparent (alpha) cards for the game to place on walls/floors -------------
enum class Decal : int { Graffiti = 0, Poster, Leak, Crack, Soot, Count };
gfx::MatId decalMaterial(Decal kind, uint32_t variant);

// --- signs & labels (text is translated with core::tr) -----------------------------------
// Text sign like the original tex(t,bg,fg,w,h): rendered at high resolution with a crisp
// SDF-free supersampled font, enamel/painted-metal look, border, wear.
Image signImage(const std::string& text, Color bg, Color fg, int w, int h, bool border = true);
gfx::MatId signMaterial(const std::string& text, Color bg, Color fg, int w, int h, bool emissive = false, bool border = true);
// Civil-defence crate side: olive boards, stencil title, serial number.
gfx::MatId crateLabelMaterial(const std::string& title, uint32_t seed);
// Panels for shelter machinery
gfx::MatId fvuPanelMaterial();
gfx::MatId generatorPanelMaterial();
gfx::MatId blackboardMaterial(uint32_t seed);
gfx::MatId imageMaterial(const std::string& assetRel);   // material from an asset PNG (e.g. icons/apartment.png)

// height (grayscale image) -> tangent-space normal map (contract convention)
Image normalFromHeight(const Image& height, float strength);

// Upload helper: Image -> Texture with mipmaps, trilinear (+ anisotropic), repeat/clamp.
// Unloads the image.
Texture2D upload(Image img, bool repeat = true);

// Generate every built-in gfx::Mat texture and the tex::Surf extras (call after
// gfx::materialsInit + core::assetsInit). quality 0/1/2 picks the resolution tier
// (-1 = use gfx::renderer().quality()). Logs timing and GPU memory.
// Debug: env DIGGER_DUMP_TEXTURES=<dir> writes every map as PNG.
void buildLibrary(int quality = -1);
// Free cached sign materials' textures (they live in the gfx registry).
void clearSignCache();

}  // namespace tex
