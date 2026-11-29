// Generates and registers all built-in material textures.
#include "tex/texgen.h"
#include "core/log.h"
#include "raylib.h"

namespace tex {

Texture2D upload(Image img, bool repeat) {
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, repeat ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
    return t;
}

static void reg(gfx::Mat m, Image img, float uvScale, float spec = 0.06f, float shin = 12.0f) {
    gfx::MaterialDesc d = gfx::material(m);
    d.albedo = upload(img, true);
    d.uvScale = uvScale;
    d.specular = spec;
    d.shininess = shin;
    gfx::setMaterial(m, d);
}

void buildLibrary() {
    double t0 = GetTime();
    using gfx::Mat;
    reg(Mat::Grain, grain(256, 11), 1.0f / 3.0f, 0.06f, 6);
    reg(Mat::Brick, brick(256, 12), 0.5f);
    reg(Mat::Concrete, concrete(256, 13), 1.0f / 3.0f);
    reg(Mat::Asphalt, asphalt(256, 14), 0.2f, 0.12f, 20);
    reg(Mat::Sidewalk, sidewalk(256, 15), 0.5f);
    reg(Mat::Grass, grass(256, 16), 0.25f, 0.03f, 4);
    reg(Mat::Dirt, dirt(256, 17), 0.3f, 0.02f, 4);
    reg(Mat::Plaster, plaster(256, 18), 1.0f / 3.0f, 0.04f, 6);
    {
        gfx::MaterialDesc d = gfx::material(Mat::PanelFacade);
        d.albedo = upload(panelFacade(512, 19), true);
        d.uvScale = 1.0f / 12.0f;
        d.specular = 0.1f;
        d.shininess = 30;
        d.nightEmissive = 1.0f;
        gfx::setMaterial(Mat::PanelFacade, d);
    }
    reg(Mat::Tiles, floorTiles(256, 20, Color{232, 224, 204, 255}, Color{122, 154, 168, 255}), 0.5f, 0.25f, 40);
    reg(Mat::WallTiles, wallTiles(256, 21), 0.6f, 0.3f, 50);
    reg(Mat::Wood, wood(256, 22), 0.5f, 0.1f, 20);
    reg(Mat::Parquet, parquet(256, 23), 0.5f, 0.15f, 30);
    reg(Mat::RustMetal, rustMetal(256, 24), 0.5f, 0.3f, 40);
    reg(Mat::PaintedMetal, paintedMetal(256, 25), 0.5f, 0.2f, 30);
    reg(Mat::CrateWood, crateWood(256, 26), 1.0f, 0.04f, 8);
    reg(Mat::Fabric, fabric(128, 27), 1.0f, 0.02f, 4);
    reg(Mat::Roof, roof(256, 28), 0.25f, 0.05f, 8);
    reg(Mat::Water, water(256, 29), 0.2f, 0.9f, 120);
    reg(Mat::Foliage, foliage(256, 30), 0.6f, 0.04f, 6);
    {
        gfx::MaterialDesc& g = gfx::material(Mat::Water);
        g.transparent = true;
    }
    LOGI("tex: library built in %.2f s", GetTime() - t0);
}

}  // namespace tex
