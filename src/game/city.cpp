// The city (zone "out"): road, sidewalks, panel blocks, shops, yards, garages, parked cars.
// Layout ported from the original g2/g4/g7 (coordinates in metres, same as the original).
#include "game/builders.h"
#include <cstdlib>
#include "game/game.h"
#include "game/zone_builder.h"
#include "models/models.h"
#include "tex/texgen.h"
#include <cmath>

namespace game {
using gfx::Mat;
using models::hex;

static gfx::MatId M(Mat m) { return (gfx::MatId)m; }

std::vector<Rect2> buildCity(Game& g) {
    World& w = g.world;
    w.addZone("out", {-190, 190, -190, 190}, 0, ZoneKind::Out);
    ZoneBuilder B(w, "out");
    auto& mb = B.mb;
    std::vector<Rect2> areas;
    auto area = [&](float x0, float x1, float z0, float z1) { areas.push_back({x0 - 1, x1 + 1, z0 - 1, z1 + 1}); };
    auto rnd = [&]() { return g.rand01(); };

    // ---- ground, road, sidewalks, curbs
    mb.mat(Mat::Grass);
    mb.box({0, -0.05f, 0}, {820, 0.1f, 820}, WHITE);   // extends under the distant skyline (r 300..320)
    mb.mat(Mat::Asphalt);
    mb.box({0, 0.01f, 0}, {400, 0.1f, 9}, WHITE);
    mb.mat(Mat::Sidewalk);
    mb.box({0, 0.03f, -6.5f}, {400, 0.12f, 3}, WHITE);
    mb.box({0, 0.03f, 6.5f}, {400, 0.12f, 3}, WHITE);
    mb.mat(Mat::Concrete);
    mb.box({0, 0.08f, -4.75f}, {400, 0.16f, 0.5f}, hex(0x9a9a9a));
    mb.box({0, 0.08f, 4.75f}, {400, 0.16f, 0.5f}, hex(0x9a9a9a));
    mb.mat(Mat::Plain);
    for (int i = -19; i < 20; i++) mb.box({i * 10.0f, 0.065f, 0}, {2, 0.02f, 0.2f}, hex(0xeeeeee));
    // yard paths from the sidewalk to the block rows
    mb.mat(Mat::Asphalt);
    mb.box({0, 0.0f, -20}, {360, 0.06f, 5}, hex(0xb0b0b0));
    mb.box({0, 0.0f, 56}, {320, 0.06f, 5}, hex(0xb0b0b0));

    // ---- panel blocks (original bl())
    auto block = [&](float x, float z, bool entrance) {
        const unsigned cols[3] = {0xd9cdb8, 0xc8c8c0, 0xe2d4bc};
        mb.push();
        mb.translate(x, 0, z);
        models::panelBlock(mb, 18, 16, 10, hex(cols[std::abs((int)(x / 5)) % 3]), entrance, (unsigned)(x * 7 + z));
        mb.pop();
        B.rect(x - 9, x + 9, z - 5, z + 5);
        if (!entrance) return;
        BoundingBox door = boxAt(x, 1.4f, z + 5.1f, 2.4f, 2.8f, 0.4f);
        if (x == -20) B.ac(door, "Подъезд", [&g]() { g.tp("sw", 150, -9.8f, PI); });
        else B.ac(door, "Подъезд", [&g]() { g.msg("Домофон. Здесь делать нечего"); });
        // bench in front of the entrance (grannies sit here)
        mb.push();
        mb.translate(x + 5, 0, z + 8.5f);
        models::bench(mb);
        mb.pop();
        B.rect(x + 4, x + 6, z + 8.2f, z + 8.8f);
    };
    for (float x : {-120.f, -95.f, -70.f, -45.f, -20.f, 5.f, 30.f, 55.f, 80.f, 105.f}) block(x, -32, true);
    for (float x : {-110.f, -60.f, -10.f, 40.f, 90.f}) block(x, -70, true);
    for (float x : {-100.f, -50.f, 0.f, 50.f, 100.f}) block(x, 70, true);

    // ---- shops (front faces the road, -Z)
    struct ShopDef { float x; const char* name; unsigned col, awn; const char* zone; };
    const ShopDef shops[] = {{0, "БТА", 0x4a6a8a, 0x5a7a9a, "bta"}, {22, "LambARDd", 0x7a4a6a, 0x8a5a7a, "lam"},
                             {-30, "Четверочка", 0x3a7a3a, 0x4a9a4a, "chet"}, {46, "Мебель", 0x8a5a2a, 0xa06a3a, "meb"}};
    for (auto& s : shops) {
        mb.push();
        mb.translate(s.x, 0, 16);
        mb.rotateY(PI);
        models::shopBuilding(mb, s.name, hex(s.col), hex(s.awn), (unsigned)(s.x + 100));
        mb.pop();
        B.rect(s.x - 7, s.x + 7, 12, 20);
        for (float q : {-2.3f, 2.3f}) B.rect(s.x + q - 0.25f, s.x + q + 0.25f, 11.05f - 0.8f, 11.55f - 0.8f);
        std::string zn = s.zone, nm = s.name;
        float cx = zn == "bta" ? 0 : zn == "lam" ? 40 : zn == "chet" ? -60 : -110;
        float cz = zn == "chet" ? 6.0f : 3.5f;
        B.ac(boxAt(s.x, 1.5f, 11.8f, 2.4f, 3, 0.4f), "Войти в «" + nm + "»", [&g, zn, cx, cz]() { g.tp(zn, cx, cz, 0); });
    }
    // hospital
    mb.push();
    mb.translate(70, 0, 16);
    mb.rotateY(PI);
    models::hospitalBuilding(mb);
    mb.pop();
    B.rect(63, 77, 12, 20);
    B.ac(boxAt(70, 1.1f, 11.9f, 1.4f, 2.2f, 0.4f), "Больница (войти)", [&g]() { g.tp("hosp", -170, 3.5f, 0); });

    // ---- trees along the road, lamps
    for (float x = -156; x <= 156; x += 24) {
        mb.push(); mb.translate(x, 0, -9.6f); models::tree(mb, 0.9f + rnd() * 0.4f, (unsigned)(x * 13 + 1000)); mb.pop();
        B.rect(x - 0.35f, x + 0.35f, -9.95f, -9.25f);
        bool nearShop = false;
        for (float d : {0.f, 22.f, -30.f, 46.f, 70.f}) if (std::fabs(x + 12 - d) < 8) nearShop = true;
        if (!nearShop) {
            mb.push(); mb.translate(x + 12, 0, 9.6f); models::tree(mb, 0.9f + rnd() * 0.4f, (unsigned)(x * 17 + 2000)); mb.pop();
            B.rect(x + 12 - 0.35f, x + 12 + 0.35f, 9.25f, 9.95f);
        }
    }
    for (float x = -141; x <= 150; x += 24)
        for (float q : {-1.f, 1.f}) {
            float z = q * 8.3f;
            mb.push(); mb.translate(x, 0, z); models::streetLamp(mb, q); mb.pop();
            B.rect(x - 0.2f, x + 0.2f, z - 0.2f, z + 0.2f);
        }

    // ---- parked cars on the road and in yards
    const unsigned carCols[6] = {0x7a2a2a, 0x2a4a7a, 0xcfcfcf, 0x25282c, 0x9a8a2a, 0x3a6a4a};
    auto parked = [&](float x, float z, unsigned c, float r) {
        mb.push(); mb.translate(x, 0, z); mb.rotateY(r); models::car(mb, hex(c)); mb.pop();
        B.rect(x - 2.2f, x + 2.2f, z - 1.2f, z + 1.2f);
    };
    const float roadCars[7][3] = {{-132, -2.8f, 0x7a2a2a}, {-88, 2.8f, 0x2a4a7a}, {-52, -2.8f, 0xcfcfcf}, {-14, 2.8f, 0x25282c},
                                  {34, -2.8f, 0x9a8a2a}, {72, 2.8f, 0x3a6a4a}, {118, -2.8f, 0x6a2a6a}};
    for (auto& c : roadCars) parked(c[0], c[1], (unsigned)c[2], 0);
    for (float cx : {-110.f, -95.f, -80.f, -62.f, -40.f, -8.f, 15.f, 38.f, 60.f, 85.f, 105.f})
        if (rnd() < 0.7f) parked(cx, -17, carCols[g.randInt(0, 5)], rnd() < 0.5f ? 0 : PI);
    for (int i = 0; i < 8; i++)
        if (rnd() < 0.8f) parked(-62 + i * 17.0f, 31, carCols[g.randInt(0, 5)], rnd() < 0.5f ? 0 : PI);

    // ---- yards: playground, football, basketball, pond, garages
    {
        float x = -80, z = -50;
        area(x - 10, x + 10, z - 8, z + 8);
        mb.push(); mb.translate(x, 0, z); models::playground(mb); mb.pop();
        B.rect(x + 3.7f, x + 6.3f, z - 2, z - 0.9f);
        B.rect(x - 1.3f, x + 1.3f, z + 2.7f, z + 5.3f);
        for (auto [bx, bz, s] : {std::tuple{x - 7, z - 6.5f, 0.f}, {x + 7, z - 6.5f, 0.f}, {x, z + 7.2f, PI}}) {
            mb.push(); mb.translate(bx, 0, bz); mb.rotateY(s); models::bench(mb); mb.pop();
            B.rect(bx - 1, bx + 1, bz - 0.3f, bz + 0.3f);
        }
    }
    {
        float x = 30, z = -52;
        area(x - 21, x + 21, z - 9, z + 9);
        mb.push(); mb.translate(x, 0, z); models::sportsField(mb); mb.pop();
        for (float s : {-1.f, 1.f}) for (float q : {-1.8f, 1.8f}) B.rect(x + s * 19.5f - 0.1f, x + s * 19.5f + 0.1f, z + q - 0.1f, z + q + 0.1f);
    }
    {
        float x = -40, z = 45;
        area(x - 12, x + 12, z - 11, z + 11);
        mb.push(); mb.translate(x, 0, z); models::basketballCourt(mb); mb.pop();
        for (float s : {-1.f, 1.f}) B.rect(x + s * 11 - 0.1f, x + s * 11 + 0.1f, z - 0.1f, z + 0.1f);
    }
    {
        area(40, 90, 32, 58);
        mb.mat(Mat::Dirt);
        mb.box({65, 0.02f, 45}, {15, 0.04f, 11}, hex(0x8a7a5a));
        mb.mat(Mat::Water);
        mb.box({65, 0.05f, 45}, {14, 0.05f, 10}, hex(0x8ab8d8, 200));
        B.rect(58, 72, 40, 50);
        for (int i = 0; i < 16; i++) {
            float tx = 42 + rnd() * 46, tz = 34 + rnd() * 22;
            if (tx > 55 && tx < 75 && tz > 37 && tz < 53) continue;
            mb.push(); mb.translate(tx, 0, tz); models::tree(mb, 0.9f + rnd() * 0.5f, (unsigned)(i * 31 + 7)); mb.pop();
            B.rect(tx - 0.35f, tx + 0.35f, tz - 0.35f, tz + 0.35f);
        }
        for (auto [bx, bz, r] : {std::tuple{58.f, 54.f, PI}, {72.f, 54.f, PI}, {65.f, 36.f, 0.f}}) {
            mb.push(); mb.translate(bx, 0, bz); mb.rotateY(r); models::bench(mb); mb.pop();
            B.rect(bx - 1, bx + 1, bz - 0.3f, bz + 0.3f);
        }
    }
    {
        area(57, 93, -56, -48);
        const unsigned gb[3] = {0x8a8a7a, 0x7a6a5a, 0x6a7a7a}, gd[3] = {0x6a3a2a, 0x3a5a6a, 0x5a5a3a};
        for (int i = 0; i < 6; i++) {
            float gx = 60 + i * 6.0f;
            mb.push(); mb.translate(gx, 0, -52); models::garage(mb, hex(gb[i % 3]), hex(gd[i % 3])); mb.pop();
            B.rect(gx - 2.75f, gx + 2.75f, -54, -50);
        }
    }
    // bus stops
    for (auto [x, z, s] : {std::tuple{-76.f, -7.2f, 0.f}, {76.f, 7.2f, PI}}) {
        mb.push(); mb.translate(x, 0, z); mb.rotateY(s); models::busStop(mb); mb.pop();
        B.rect(x - 1.5f, x - 1.3f, z - 0.1f, z + 0.1f);
        B.rect(x + 1.3f, x + 1.5f, z - 0.1f, z + 0.1f);
        mb.push(); mb.translate(x + 2.5f, 0, z); mb.rotateY(s);
        mb.mat(tex::signMaterial("17:25", Color{30, 60, 120, 255}, WHITE, 128, 64, false));
        mb.boxLabel({0, 2.2f, 0}, {0.5f, 0.3f, 0.04f}, WHITE);
        mb.mat(Mat::PaintedMetal);
        mb.box({0, 1.1f, 0}, {0.06f, 2.2f, 0.06f}, hex(0x445566));
        mb.pop();
    }
    // trash containers
    for (auto [dx, dz] : {std::pair{-107.5f, -30.f}, {-57.5f, -30.f}, {-7.5f, -30.f}, {42.5f, -30.f}, {92.5f, -30.f}, {-85.f, -68.f}, {-35.f, -68.f},
                          {15.f, -68.f}, {65.f, -68.f}, {-75.f, 68.f}, {-25.f, 68.f}, {25.f, 68.f}, {75.f, 68.f}}) {
        mb.push(); mb.translate(dx, 0, dz); models::trashBin(mb); mb.pop();
        B.rect(dx - 0.9f, dx + 0.9f, dz - 0.55f, dz + 0.55f);
    }
    // distant city silhouette ("город Акрополис") at the edges
    mb.mat(Mat::PanelFacade);
    for (int i = 0; i < 24; i++) {
        float a = i / 24.0f * 2 * PI;
        float r = 300 + (i % 3) * 10;
        float hgt = 25 + (i * 37 % 20);
        mb.push(); mb.translate(cosf(a) * r, 0, sinf(a) * r); mb.rotateY(-a + PI / 2);
        mb.box({0, hgt / 2, 0}, {30, hgt, 12}, hex(0xb8b4ac));
        mb.pop();
    }
    B.finish();

    // street lamps as point lights (used at night; renderer picks the nearest)
    Zone* out = w.zone("out");
    for (float x = -141; x <= 150; x += 24)
        for (float q : {-1.f, 1.f}) out->lights.push_back({{x, 5.7f, q * 8.3f - q * 1.6f}, {1.0f, 0.85f, 0.6f}, 2.6f, 18});
    return areas;
}

}  // namespace game
