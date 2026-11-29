// Generates and registers all built-in material textures (PBR sets) + extra tex::Surf materials.
#include "tex/texgen.h"
#include "tex/pbr.h"
#include "tex/cache.h"
#include "core/log.h"
#include "gfx/renderer.h"
#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace tex {

static gfx::MatId g_surf[(int)Surf::Count] = {};
static Texture2D g_macro{};
static size_t g_gpuBytes = 0;

gfx::MatId mat(Surf s) { return g_surf[(int)s]; }
Texture2D macroTexture() { return g_macro; }

static size_t texBytes(int w, int h) { return (size_t)w * h * 4 * 4 / 3; }   // RGBA8 + mip chain

Texture2D upload(Image img, bool repeat) {
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    // anisotropic on top of trilinear (rlgl clamps to the driver maximum)
    rlTextureParameters(t.id, RL_TEXTURE_FILTER_ANISOTROPIC, 8);
    SetTextureWrap(t, repeat ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
    g_gpuBytes += texBytes(t.width, t.height);
    return t;
}

Image normalFromHeight(const Image& hIn, float strength) {
    Image h = ImageCopy(hIn);
    ImageFormat(&h, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Surface s(h.width);
    const Color* c = (const Color*)h.data;
    for (int i = 0; i < h.width * h.height && i < s.n * s.n; i++) s.h[i] = (c[i].r + c[i].g + c[i].b) / (3.0f * 255.0f);
    UnloadImage(h);
    BakeOpts o;
    o.normalStrength = strength;
    o.cavityAO = 0;
    PbrImages p = bake(s, o);
    Image out = p.normal;
    p.normal = Image{};
    p.unload();
    return out;
}

namespace {

using GenFn = void (*)(Surface&, uint32_t);

struct Job {
    const char* name;
    int builtin;          // gfx::Mat id or -1
    int extra;            // tex::Surf id or -1
    GenFn fn;
    int sizeClass;        // 0 big, 1 medium, 2 small
    uint32_t seed;
    float uvScale;
    BakeOpts bake;
    float normalScale = 1.0f;
    PbrImages out{};
    int size = 0;
};

void genTilesFloor(Surface& s, uint32_t seed) { genFloorTiles(s, seed, 0xe8e0cc, 0x7a9aa8); }

BakeOpts B(float nrm, float cav = 0.6f, int rad = 4, float alb = 0.25f) {
    BakeOpts o;
    o.normalStrength = nrm;
    o.cavityAO = cav;
    o.cavityRadius = rad;
    o.albedoCavity = alb;
    return o;
}

int tierFor(int quality) {
#if defined(DIGGER_ANDROID)
    return quality >= 1 ? 1 : 0;   // phones: 512 big / 256 others at most (GPU memory)
#else
    return quality <= 0 ? 1 : 2;                      // desktop: 1024 big
#endif
}

int sizeFor(int tier, int cls) {
    static const int T[3][3] = {{256, 256, 128}, {512, 256, 256}, {1024, 512, 512}};
    return T[tier][cls];
}

void dumpMaps(const std::string& dir, const Job& j) {
    std::string b = dir + "/" + j.name;
    ExportImage(j.out.albedo, (b + "_albedo.png").c_str());
    ExportImage(j.out.normal, (b + "_normal.png").c_str());
    ExportImage(j.out.orm, (b + "_orm.png").c_str());
}

Image genMacro(int n) {
    Image im = GenImageColor(n, n, BLACK);
    Color* p = (Color*)im.data;
    parallelFor(n, [&](int y) {
        for (int x = 0; x < n; x++) {
            float u = (x + 0.5f) / n, v = (y + 0.5f) / n;
            float a = nG(u, v, 3, 901, 4), b = nG(u, v, 8, 902, 4), c = nG(u, v, 24, 903, 3);
            Voronoi vo = nV(u, v, 6, 904);
            p[y * n + x] = Color{clampByte(a * 255), clampByte(b * 255), clampByte(c * 255), (unsigned char)(vo.id & 255)};
        }
    });
    return im;
}

}  // namespace

void buildLibrary(int quality) {
    double t0 = GetTime();
    g_gpuBytes = 0;
    if (quality < 0) quality = gfx::renderer().quality();
    int tier = tierFor(quality);
    if (const char* tv = getenv("DIGGER_TEX_TIER")) tier = std::clamp(atoi(tv), 0, 2);   // testing: force a tier
    using gfx::Mat;
    const int E = -1;
    std::vector<Job> jobs = {
        {"panel_facade", (int)Mat::PanelFacade, E, genPanelFacade, 0, 19, 1.0f / 12.0f, B(2.0f, 0.5f, 3, 0.2f)},
        {"asphalt", (int)Mat::Asphalt, E, genAsphalt, 0, 14, 0.2f, B(2.5f, 0.5f, 3)},
        {"grass", (int)Mat::Grass, E, genGrass, 0, 16, 0.25f, B(2.0f, 0.6f, 3)},
        {"brick", (int)Mat::Brick, E, genBrick, 1, 12, 0.5f, B(4.0f, 0.6f, 4)},
        {"silicate_brick", E, (int)Surf::SilicateBrick, genSilicateBrick, 1, 31, 0.5f, B(4.0f, 0.6f, 4)},
        {"concrete", (int)Mat::Concrete, E, genConcrete, 1, 13, 1.0f / 3.0f, B(2.5f, 0.5f, 4)},
        {"plaster", (int)Mat::Plaster, E, genPlaster, 0, 18, 1.0f / 3.0f, B(2.0f, 0.4f, 4, 0.15f)},
        {"shelter_wall", E, (int)Surf::ShelterWall, genShelterWall, 0, 32, 0.25f, B(2.5f, 0.5f, 4)},
        {"shelter_wall_blue", E, (int)Surf::ShelterWallBlue, genShelterWallBlue, 0, 33, 0.25f, B(2.5f, 0.5f, 4)},
        {"shelter_floor", E, (int)Surf::ShelterFloor, genShelterFloor, 0, 34, 0.25f, B(2.5f, 0.5f, 4)},
        {"sidewalk", (int)Mat::Sidewalk, E, genSidewalk, 1, 15, 0.5f, B(3.0f, 0.6f, 3)},
        {"dirt", (int)Mat::Dirt, E, genDirt, 1, 17, 0.3f, B(3.0f, 0.6f, 3)},
        {"roof", (int)Mat::Roof, E, genRoof, 1, 28, 0.25f, B(2.5f, 0.5f, 3)},
        {"grain", (int)Mat::Grain, E, genGrain, 1, 11, 1.0f / 3.0f, B(1.5f, 0.4f, 3, 0.15f)},
        {"tiles", (int)Mat::Tiles, E, genTilesFloor, 1, 20, 0.5f, B(3.0f, 0.6f, 3)},
        {"wall_tiles", (int)Mat::WallTiles, E, genWallTiles, 1, 21, 0.6f, B(3.0f, 0.6f, 3)},
        {"wood", (int)Mat::Wood, E, genWood, 1, 22, 0.5f, B(2.0f, 0.4f, 3, 0.15f)},
        {"parquet", (int)Mat::Parquet, E, genParquet, 1, 23, 0.5f, B(2.5f, 0.5f, 3)},
        {"rust_metal", (int)Mat::RustMetal, E, genRustMetal, 1, 24, 0.5f, B(2.5f, 0.5f, 3)},
        {"painted_metal", (int)Mat::PaintedMetal, E, genPaintedMetal, 1, 25, 0.5f, B(2.0f, 0.3f, 3, 0.1f)},
        {"crate_wood", (int)Mat::CrateWood, E, genCrateWood, 1, 26, 1.0f, B(2.0f, 0.5f, 3)},
        {"fabric", (int)Mat::Fabric, E, genFabric, 2, 27, 1.0f, B(1.5f, 0.3f, 2, 0.1f)},
        {"water", (int)Mat::Water, E, genWater, 2, 29, 0.2f, B(1.0f, 0.0f)},
        {"foliage", (int)Mat::Foliage, E, genFoliage, 2, 30, 0.6f, B(2.0f, 0.5f, 3)},
        {"glass", (int)Mat::Glass, E, genGlass, 2, 35, 0.5f, B(0.3f, 0.0f)},
        {"car_paint", E, (int)Surf::CarPaint, genCarPaint, 2, 36, 1.0f, B(1.0f, 0.2f, 2, 0.0f)},
        {"cardboard", E, (int)Surf::Cardboard, genCardboard, 2, 37, 2.0f, B(1.5f, 0.3f, 2)},
        {"rubber", E, (int)Surf::Rubber, genRubber, 2, 38, 4.0f, B(1.0f, 0.3f, 2, 0.1f)},
        {"linoleum", E, (int)Surf::Linoleum, genLinoleum, 1, 39, 0.5f, B(1.0f, 0.3f, 2)},
        {"wallpaper", E, (int)Surf::Wallpaper, genWallpaper, 1, 40, 1.0f / 3.0f, B(1.0f, 0.2f, 2, 0.1f)},
        {"galvanized", E, (int)Surf::Galvanized, genGalvanized, 2, 41, 0.5f, B(1.0f, 0.2f, 2)},
        {"road_paint", E, (int)Surf::RoadPaint, genRoadPaint, 2, 42, 0.5f, B(1.5f, 0.4f, 2)},
    };
    for (auto& j : jobs) j.size = sizeFor(tier, j.sizeClass);
    // biggest first for load balance
    std::vector<int> order(jobs.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return jobs[a].size > jobs[b].size; });

    // cache key: hash of tiny probe renders of every generator (+ sizes) -> any change to the
    // generator code or the table invalidates cached maps automatically
    const bool useCache = cache::enabled();
    uint32_t key = 2166136261u;
    std::vector<std::vector<unsigned char>> cached(jobs.size());
    int fromCache = 0;
    if (useCache) {
        std::vector<uint32_t> probe(jobs.size());
        parallelFor((int)jobs.size(), [&](int k) {
            Surface s(32);
            jobs[k].fn(s, jobs[k].seed);
            PbrImages p = bake(s, jobs[k].bake);
            uint32_t h = 2166136261u;
            for (const Image* im : {&p.albedo, &p.normal, &p.orm}) {
                const unsigned char* d = (const unsigned char*)im->data;
                for (int i = 0; i < 32 * 32 * 4; i++) h = (h ^ d[i]) * 16777619u;
            }
            p.unload();
            probe[k] = h ^ (uint32_t)jobs[k].size * 2654435761u;
        });
        for (uint32_t h : probe) key = (key ^ h) * 16777619u;
        for (size_t k = 0; k < jobs.size(); k++) cached[k] = cache::readFile(jobs[k].name);
    }
    std::vector<std::vector<unsigned char>> toWrite(jobs.size());

    // CPU synthesis: one material per worker thread (inner loops then run serially)
    parallelFor((int)jobs.size(), [&](int k) {
        int ji = order[k];
        Job& j = jobs[ji];
        if (useCache && cache::decode(cached[ji], key, j.size, j.out)) {
            j.size = -j.size;   // mark as loaded
            return;
        }
        Surface s(j.size);
        j.fn(s, j.seed);
        j.out = bake(s, j.bake);
        if (useCache) toWrite[ji] = cache::encode(j.out, key);
    });
    for (auto& j : jobs)
        if (j.size < 0) { j.size = -j.size; fromCache++; }
    cached.clear();
    size_t written = 0;
    for (size_t k = 0; k < jobs.size(); k++)
        if (!toWrite[k].empty() && cache::writeFile(jobs[k].name, toWrite[k])) written += toWrite[k].size();
    if (useCache) printf("tex: cache %d/%d materials loaded, %.1f MB written\n", fromCache, (int)jobs.size(), written / 1048576.0);
    double tGen = GetTime() - t0;

    const char* dumpDir = getenv("DIGGER_DUMP_TEXTURES");
    if (dumpDir && *dumpDir) {
        MakeDirectory(dumpDir);
        for (auto& j : jobs) dumpMaps(dumpDir, j);
        LOGI("tex: dumped %d materials to %s", (int)jobs.size(), dumpDir);
        for (int k = 0; k < (int)Decal::Count; k++)
            for (uint32_t v = 0; v < 2; v++) decalMaterial((Decal)k, v);
    }

    // GPU upload + registration (main thread)
    for (auto& j : jobs) {
        gfx::MaterialDesc d = j.builtin >= 0 ? gfx::material((gfx::MatId)j.builtin) : gfx::MaterialDesc{};
        d.albedo = upload(j.out.albedo, true);
        d.normal = upload(j.out.normal, true);
        d.orm = upload(j.out.orm, true);
        j.out = PbrImages{};
        d.uvScale = j.uvScale;
        d.normalScale = j.normalScale;
        d.roughness = -1.0f;   // ORM present: per-texel roughness/metal
        if (j.builtin >= 0) {
            gfx::Mat m = (gfx::Mat)j.builtin;
            if (m == gfx::Mat::PanelFacade) d.nightEmissive = 1.0f;
            if (m == gfx::Mat::Water || m == gfx::Mat::Glass) d.transparent = true;
            gfx::setMaterial(m, d);
        } else {
            if (j.extra == (int)Surf::ShelterFloor || j.extra == (int)Surf::RoadPaint || j.extra == (int)Surf::Linoleum) d.wetable = j.extra != (int)Surf::Linoleum;
            g_surf[j.extra] = gfx::addMaterial(d);
        }
    }
    if (!g_macro.id) g_macro = upload(genMacro(256), true);
    char msg[256];
    snprintf(msg, sizeof msg, "tex: library built in %.2f s (synthesis %.2f s on %d threads, tier %d, %d materials), GPU ~%.1f MB",
             GetTime() - t0, tGen, threadCount(), tier, (int)jobs.size(), g_gpuBytes / (1024.0 * 1024.0));
    LOGI("%s", msg);
#if !defined(DIGGER_ANDROID)
    printf("%s\n", msg);   // visible in headless (--screenshot/--autotest) runs too
#endif
}

}  // namespace tex
