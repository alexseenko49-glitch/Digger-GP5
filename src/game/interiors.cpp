// Interiors at y = 300: shops (БТА, LambARDd, Четверочка, Мебель), hospital, the player's
// apartment and the stairwell (подъезд). Ported from the original g4/g5/g8.
#include "game/builders.h"
#include <algorithm>
#include "game/game.h"
#include "game/items.h"
#include "game/zone_builder.h"
#include "models/models.h"
#include "raymath.h"
#include "tex/texgen.h"
#include <cmath>

namespace game {
using gfx::Mat;
using models::hex;
static gfx::MatId M(Mat m) { return (gfx::MatId)m; }
static const unsigned kBook[5] = {0xa03030, 0x2a5a8a, 0x3a7a3a, 0xc8a030, 0x6a3a7a};

static void addClerk(Game& g, const std::string& zone, Vector3 pos, unsigned shirt, float ry, bool female, bool clerk = true) {
    models::PersonStyle st;
    st.shirt = hex(shirt);
    st.female = female;
    StaticPerson p;
    p.model = std::make_shared<models::PersonModel>(models::buildPerson(st));
    p.zone = zone;
    p.pos = pos;
    p.ry0 = p.ry = ry;
    p.clerk = clerk;
    g.people.push_back(p);
}

// item for sale on a counter: model prop + interactable
static void shopItem(Game& g, const std::string& zone, const std::string& n, float x, float y, float z, int price) {
    const gfx::MeshSet* ms = models::itemModel(n);
    if (ms) g.world.addProp(zone, ms, MatrixMultiply(MatrixScale(1.4f, 1.4f, 1.4f), MatrixTranslate(x, y, z)));
    g.world.addInteract(zone, boxAt(x, y + 0.3f, z, 0.6f, 0.6f, 0.6f), n + " — " + std::to_string(price) + " грн (тапни, чтобы купить)",
                        [&g, n, price]() { g.buy(n, price); });
}

static void exitDoor(Game& g, ZoneBuilder& B, float x, float y, float z, float tx, float tz, float tyaw = 0) {
    BoundingBox b = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, x, y + 1.1f, z, M(Mat::Wood));
    B.ac(b, "Выйти на улицу", [&g, tx, tz, tyaw]() { g.tp("out", tx, tz, tyaw); });
}

void buildInteriors(Game& g) {
    World& w = g.world;
    const Vector3 warm = {1.0f, 0.85f, 0.65f};

    // ------------------------------------------------------------ БТА (tools, bags, repair)
    {
        w.addZone("bta", {}, 300, ZoneKind::In);
        ZoneBuilder B(w, "bta");
        B.roomShell(0, 0, 300, 14, 10, 3.5f, 0x8a9aa8, 0x555555, M(Mat::Plaster), M(Mat::Tiles));
        B.wl(B.bx(12, 1.6f, 0.8f, 0x6a5a4a, 0, 300.8f, -4, M(Mat::Wood)));
        auto& st = items::btaStock();
        for (size_t i = 0; i < st.size(); i++) shopItem(g, "bta", st[i].first, -5.6f + i * 1.6f, 301.6f, -4, st[i].second);
        exitDoor(g, B, 0, 300, 4.7f, 0, 10);
        BoundingBox desk = B.bx(2.4f, 1, 0.8f, 0x6a4a2a, 5, 300.5f, -1.4f, M(Mat::Wood));
        B.wl(desk);
        B.ac(desk, "Продавец", [&g]() { g.openBtaShop(); });
        B.ac(boxAt(5, 301, -2.4f, 0.8f, 2, 0.8f), "Продавец", [&g]() { g.openBtaShop(); });
        addClerk(g, "bta", {5, 300, -2.4f}, 0x2a5a8a, 0, false);
        // wall clock + sign
        B.label(3, 0.8f, 0.05f, 0, 302.6f, -4.75f, tex::signMaterial("БТА · ИНСТРУМЕНТ", Color{40, 50, 60, 255}, Color{232, 192, 48, 255}, 512, 128, true));
        B.light({0, 303.2f, 0}, warm, 1.0f, 14);
        B.light({4, 303.2f, -3}, warm, 0.6f, 9);
        B.finish();
    }
    // ------------------------------------------------------------ LambARDd (pawn shop: sell masks)
    {
        w.addZone("lam", {}, 300, ZoneKind::In);
        ZoneBuilder B(w, "lam");
        B.roomShell(40, 0, 300, 14, 10, 3.5f, 0x9a7a8a, 0x4a4a4a, M(Mat::Plaster), M(Mat::Parquet));
        BoundingBox c = B.bx(5, 1, 1.2f, 0x6a4a2a, 40, 300.5f, -1.5f, M(Mat::Wood));
        B.wl(c);
        B.ac(c, "Прилавок: продать противогазы", [&g]() { g.openSellPanel(); });
        addClerk(g, "lam", {40, 300, -2.6f}, 0x7a4a6a, 0, true);
        B.bx(8.6f, 0.12f, 0.9f, 0x6a4a2a, 40, 301.5f, -4.2f, M(Mat::Wood));
        int i = 0;
        for (auto& [n, p] : items::maskPrices()) {
            const gfx::MeshSet* ms = models::itemModel(n);
            if (ms) w.addProp("lam", ms, MatrixMultiply(MatrixScale(1.3f, 1.3f, 1.3f), MatrixTranslate(36.2f + i * 1.25f, 301.0f, -4.2f)));
            i++;
        }
        B.label(4, 0.8f, 0.05f, 40, 302.8f, -4.75f, tex::signMaterial("LambARDd · СКУПКА", Color{60, 30, 50, 255}, Color{255, 220, 120, 255}, 512, 128, true));
        exitDoor(g, B, 40, 300, 4.7f, 22, 10);
        B.light({40, 303.2f, 0}, warm, 1.0f, 14);
        B.finish();
    }
    // ------------------------------------------------------------ Четверочка (food)
    {
        w.addZone("chet", {}, 300, ZoneKind::In);
        ZoneBuilder B(w, "chet");
        B.roomShell(-60, 0, 300, 20, 16, 3.8f, 0x9ab89a, 0x666666, M(Mat::Plaster), M(Mat::Tiles));
        B.wl(B.bx(18, 1.6f, 0.8f, 0x6a5a4a, -60, 300.8f, -7, M(Mat::Wood)));
        auto foods = items::foodNames();
        for (size_t i = 0; i < foods.size(); i++) shopItem(g, "chet", foods[i], -67.2f + i * 2, 301.6f, -7, items::foods().at(foods[i]).price);
        for (int k = 0; k < 2; k++) {
            float rx = k ? -56.f : -64.f;
            B.wl(B.bx(8, 1.4f, 0.8f, 0x6a5a4a, rx, 300.7f, -1, M(Mat::Wood)));
            for (int j = 0; j < 4; j++) {
                const std::string& n = foods[k * 4 + j];
                shopItem(g, "chet", n, rx - 3 + j * 2, 301.4f, -1, items::foods().at(n).price);
            }
        }
        BoundingBox till = B.bx(3, 1, 1, 0x6a4a2a, -54, 300.5f, 3.5f, M(Mat::Wood));
        B.wl(till);
        addClerk(g, "chet", {-54, 300, 4.7f}, 0x3a7a3a, PI, true);
        B.ac(boxAt(-54, 301, 4.7f, 0.8f, 2, 0.8f), "Продавец", [&g]() {
            g.msg("Продавец: «Добро пожаловать в Четверочку! Еда и вода на полках — тапай, чтобы взять».", 5000 / 1000.f);
        });
        B.label(6, 1, 0.05f, -60, 302.9f, -7.75f, tex::signMaterial("ЧЕТВЕРОЧКА", Color{211, 51, 51, 255}, WHITE, 512, 128, true));
        BoundingBox d = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, -60, 301.1f, 7.7f, M(Mat::Wood));
        B.ac(d, "Выйти на улицу", [&g]() { g.tp("out", -30, 10, 0); });
        B.light({-60, 303.5f, -3}, {1, 0.95f, 0.85f}, 1.1f, 16);
        B.light({-60, 303.5f, 4}, {1, 0.95f, 0.85f}, 0.8f, 12);
        B.finish();
    }
    // ------------------------------------------------------------ Мебель (furniture)
    {
        w.addZone("meb", {}, 300, ZoneKind::In);
        ZoneBuilder B(w, "meb");
        B.roomShell(-110, 0, 300, 18, 10, 3.8f, 0xb8a080, 0x5a4a3a, M(Mat::Plaster), M(Mat::Parquet));
        exitDoor(g, B, -110, 300, 4.7f, 46, 10);
        auto& fl = items::furnitureList();
        for (size_t i = 0; i < fl.size(); i++) {
            const gfx::MeshSet* ms = models::furnitureModel(fl[i].first);
            float x = -116.6f + (i % 5) * 3.5f, z = (i / 5 == 0) ? -3.4f : (i / 5 == 1) ? -0.2f : 2.8f;
            if (i / 5 == 2 && x > -107) continue;   // keep the counter area free
            if (ms) {
                w.addProp("meb", ms, MatrixTranslate(x, 300, z));
                if (fl[i].first != "Ковёр") B.rect(ms->bounds.min.x + x, ms->bounds.max.x + x, ms->bounds.min.z + z, ms->bounds.max.z + z);
            }
        }
        BoundingBox cn = B.bx(3, 1, 1.1f, 0x6a4a2a, -104, 300.5f, 2.4f, M(Mat::Wood));
        B.wl(cn);
        B.ac(cn, "Каталог мебели (тапни)", [&g]() { g.openFurnitureCatalog(); });
        shopItem(g, "meb", "Молоток", -104.8f, 301, 2.4f, 40);
        addClerk(g, "meb", {-104, 300, 3.7f}, 0x8a5a2a, PI, false);
        B.ac(boxAt(-104, 301, 3.7f, 0.8f, 2, 0.8f), "Продавец", [&g]() {
            g.msg("Продавец: «Мебель — в каталоге на прилавке. Без молотка дома её не поставишь, он тоже тут, 40 грн».", 6);
        });
        B.light({-110, 303.5f, 0}, warm, 1.1f, 16);
        B.finish();
    }
    // ------------------------------------------------------------ hospital (respawn point)
    {
        w.addZone("hosp", {}, 300, ZoneKind::In);
        ZoneBuilder B(w, "hosp");
        B.roomShell(-170, 0, 300, 16, 10, 3.8f, 0xe8ecec, 0xa8b8b8, M(Mat::WallTiles), M(Mat::Tiles));
        BoundingBox d = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, -170, 301.1f, 4.7f, M(Mat::Wood));
        B.ac(d, "Выйти на улицу", [&g]() { g.tp("out", 70, 10, 0); });
        const gfx::MeshSet* bed = models::furnitureModel("Кровать");
        for (float x : {-174.f, -170.f, -166.f}) {
            if (bed) w.addProp("hosp", bed, MatrixTranslate(x, 300, -3.7f));
            B.rect(x - 0.75f, x + 0.75f, -4.75f, -2.65f);
        }
        addClerk(g, "hosp", {-166, 300, 1.8f}, 0xe8e8f0, PI, true);
        B.ac(boxAt(-166, 301, 1.8f, 0.8f, 2, 0.8f), "Медсестра", [&g]() { g.msg("Медсестра: «Тебя привезли без сознания. Отдохни, потом можешь идти».", 5); });
        B.light({-170, 303.5f, 0}, {0.9f, 0.95f, 1.0f}, 1.2f, 16);
        B.finish();
    }
    // ------------------------------------------------------------ the apartment ("ap")
    {
        Zone& ap = w.addZone("ap", {70, 106, -14, 5}, 300, ZoneKind::In);
        (void)ap;
        ZoneBuilder B(w, "ap");
        auto fl2 = [&](float x0, float x1, float z0, float z1, unsigned c, gfx::MatId m) { B.bx(x1 - x0, 0.2f, z1 - z0, c, (x0 + x1) / 2, 299.9f, (z0 + z1) / 2, m); };
        // walls with door gaps: horizontal (along X) and vertical (along Z)
        auto wh = [&](float z, float x0, float x1, std::vector<std::pair<float, float>> gaps, unsigned col) {
            float a = x0;
            gaps.push_back({x1 + 9, 0});
            for (auto [gc, gw] : gaps) {
                float b = std::min(gc - gw / 2, x1);
                if (b > a) B.wl(B.bx(b - a, 3.4f, 0.4f, col, (a + b) / 2, 301.7f, z, M(Mat::Plaster)));
                if (gw > 0) B.bx(gw, 1.1f, 0.4f, col, gc, 302.85f, z, M(Mat::Plaster));
                a = gc + gw / 2;
            }
        };
        auto wv = [&](float x, float z0, float z1, std::vector<std::pair<float, float>> gaps, unsigned col) {
            float a = z0;
            gaps.push_back({z1 + 9, 0});
            for (auto [gc, gw] : gaps) {
                float b = std::min(gc - gw / 2, z1);
                if (b > a) B.wl(B.bx(0.4f, 3.4f, b - a, col, x, 301.7f, (a + b) / 2, M(Mat::Plaster)));
                if (gw > 0) B.bx(0.4f, 1.1f, gw, col, x, 302.85f, gc, M(Mat::Plaster));
                a = gc + gw / 2;
            }
        };
        auto fu = [&](float w_, float h, float d, unsigned c, float x, float z, float y0 = 0, gfx::MatId m = M(Mat::Wood)) {
            BoundingBox b = B.bx(w_, h, d, c, x, 300 + y0 + h / 2, z, m);
            B.wl(b);
            return b;
        };
        auto dc = [&](float w_, float h, float d, unsigned c, float x, float y, float z, gfx::MatId m = M(Mat::Grain)) { return B.bx(w_, h, d, c, x, 300 + y, z, m); };

        fl2(94, 106, -5, 5, 0xffffff, M(Mat::Parquet));
        fl2(82, 94, -5, 5, 0xffffff, M(Mat::Tiles));
        fl2(94, 106, -14, -5, 0xe0d0c0, M(Mat::Parquet));
        fl2(82, 94, -14, -5, 0xdfe8e8, M(Mat::WallTiles));
        fl2(70, 82, -5, 5, 0xd0c0b0, M(Mat::Parquet));
        B.bx(36, 0.2f, 19, 0xe8e0d0, 88, 303.5f, -4.5f, M(Mat::Plaster));
        wh(5, 70, 106, {}, 0xcdbb9a);
        wh(-14, 82, 106, {}, 0x9bb0c4);
        wh(-5, 94, 106, {{104, 1.2f}}, 0xd6cdb8);
        wh(-5, 82, 94, {}, 0xc8d8d4);
        wh(-5, 70, 82, {}, 0xb8a898);
        wv(106, -14, 5, {}, 0xcdbb9a);
        wv(70, -5, 5, {}, 0xb8a898);
        wv(82, -14, -5, {}, 0xc8d8d4);
        wv(94, -5, 5, {{-1.5f, 1.6f}}, 0xd6cdb8);
        wv(94, -14, -5, {{-9.5f, 1.2f}}, 0xd6cdb8);
        wv(82, -5, 5, {{-1.5f, 1.6f}}, 0xd6cdb8);
        // living room
        fu(1.1f, 0.5f, 3.2f, 0x7a3b3b, 102.5f, 1.6f, 0, M(Mat::Fabric));
        dc(0.3f, 1, 3.2f, 0x6a2f2f, 101.9f, 0.5f, 1.6f, M(Mat::Fabric));
        fu(0.8f, 0.6f, 3, 0x3a2a1a, 105.4f, 1.6f);
        dc(0.12f, 1.1f, 1.9f, 0x0a0a0a, 105.55f, 1.15f, 1.6f, M(Mat::Plain));
        B.label(0.02f, 0.95f, 1.7f, 105.47f, 301.15f, 1.6f, tex::signMaterial("НОВОСТИ", Color{28, 51, 88, 255}, WHITE, 256, 128, true));
        fu(0.7f, 0.45f, 1.6f, 0x6a4a2a, 100.4f, 0.6f);
        fu(0.5f, 2.2f, 2.2f, 0x5a3a1e, 94.45f, 3.6f);
        for (int r = 0; r < 3; r++)
            for (int k = 0; k < 8; k++) dc(0.3f, 0.34f, 0.18f, kBook[(k + r) % 5], 94.75f, 0.5f + r * 0.7f, 2.65f + k * 0.26f, M(Mat::Plain));
        B.mb.mat(Mat::Foliage);
        B.mb.sphere({98.3f, 300.85f, 4.4f}, 0.38f, hex(0x6fa06a), 6, 10);
        B.wl(B.bx(0.5f, 0.45f, 0.5f, 0xa0522d, 98.3f, 300.225f, 4.4f));
        B.label(4.4f, 3.3f, 0.05f, 100, 301.7f, -4.75f, tex::imageMaterial("icons/apartment.png"));
        dc(1.2f, 0.02f, 0.8f, 0x8a2a2a, 100, 0.01f, 2.4f, M(Mat::Fabric));
        // front door to the stairwell
        BoundingBox door = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, 100, 301.1f, 4.7f, M(Mat::Wood));
        B.ac(door, "Выйти в подъезд", [&g]() { g.tp("sw", 150, 9.8f, 0); });
        // kitchen
        fu(9, 0.9f, 0.8f, 0xcfc4a8, 87, -4.4f);
        dc(9, 0.06f, 0.85f, 0x3a3a3a, 87, 0.93f, -4.4f, M(Mat::Plain));
        dc(9, 0.9f, 0.05f, 0xdde8ea, 87, 1.45f, -4.78f, M(Mat::WallTiles));
        dc(9, 0.8f, 0.4f, 0xcfc4a8, 87, 2.1f, -4.6f, M(Mat::Wood));
        BoundingBox fr = fu(1.1f, 2, 0.9f, 0xe8e8e8, 92.7f, -4.3f, 0, M(Mat::PaintedMetal));
        B.ac(fr, "Холодильник (открыть)", [&g]() { g.openFridge(&g.kitchenFridge, "Холодильник"); });
        dc(0.8f, 0.04f, 0.7f, 0x1a1a1a, 89.5f, 0.96f, -4.4f, M(Mat::Plain));
        fu(2.2f, 0.08f, 1.2f, 0x7a5a3a, 88, 1.4f, 0.7f);
        for (auto [a, b] : {std::pair{-1.f, -.5f}, {1.f, -.5f}, {-1.f, .5f}, {1.f, .5f}}) dc(0.08f, 0.7f, 0.08f, 0x5a3a1e, 88 + a * 0.95f, 0.35f, 1.4f + b * 0.5f, M(Mat::Wood));
        // bedroom
        fu(2.2f, 0.45f, 2.9f, 0x5a3a1e, 100, -12.1f);
        dc(2, 0.2f, 2.7f, 0xf0eadf, 100, 0.55f, -12.1f, M(Mat::Fabric));
        dc(2.04f, 0.12f, 1.7f, 0x3a5a8a, 100, 0.7f, -11.55f, M(Mat::Fabric));
        fu(0.8f, 2.4f, 2.4f, 0x6a5038, 105.3f, -9);
        dc(3, 0.02f, 2, 0x4a6a8a, 100, 0.01f, -8.2f, M(Mat::Fabric));
        // bathroom
        fu(2.4f, 0.6f, 0.9f, 0xf4f4f4, 86, -13.3f, 0, M(Mat::WallTiles));
        dc(2.2f, 0.04f, 0.7f, 0x9fd0e8, 86, 0.62f, -13.3f, M(Mat::Plain));
        fu(0.6f, 0.85f, 0.45f, 0xf4f4f4, 90, -13.55f, 0, M(Mat::WallTiles));
        fu(0.45f, 0.4f, 0.7f, 0xf8f8f8, 93.45f, -12.3f, 0, M(Mat::WallTiles));
        // study
        fu(2.4f, 0.06f, 0.8f, 0x6a4a2a, 75, -4.3f, 0.74f);
        dc(0.9f, 0.55f, 0.06f, 0x111111, 75, 1.3f, -4.5f, M(Mat::Plain));
        B.label(0.82f, 0.47f, 0.01f, 75, 301.3f, -4.46f, tex::signMaterial("DOS", Color{6, 32, 12, 255}, Color{119, 255, 119, 255}, 256, 128, true));
        fu(0.5f, 2.2f, 3, 0x5a3a1e, 70.45f, 2.2f);
        B.label(0.04f, 1.2f, 1.8f, 70.22f, 301.6f, -2.5f, tex::signMaterial("УБЕЖИЩА", Color{42, 58, 36, 255}, Color{200, 232, 176, 255}, 256, 128, false));
        if (auto* gm = models::itemModel("ГП-5")) w.addProp("ap", gm, MatrixMultiply(MatrixMultiply(MatrixScale(1.2f, 1.2f, 1.2f), MatrixRotateY(PI / 2)), MatrixTranslate(70.6f, 300.9f, -0.1f)));
        // lights
        for (auto p : {Vector3{100, 303, 0}, {88, 303, 0}, {100, 303, -9.5f}, {76, 303, 0}, {88, 303, -9.5f}}) B.light(p, {1, 0.88f, 0.7f}, 0.9f, 14);
        B.finish();
    }
    // ------------------------------------------------------------ stairwell ("sw")
    {
        Zone& sw = w.addZone("sw", {}, 300, ZoneKind::In);
        sw.heightFn = [](float, float z) { return std::min(4.0f, std::max(0.0f, std::ceil(z + 4) / 3.0f)); };
        ZoneBuilder B(w, "sw");
        B.roomShell(150, 0, 300, 6, 24, 8, 0x9a9a8a, 0x666666, M(Mat::Plaster), M(Mat::Tiles));
        for (int j = 0; j < 12; j++) {
            float t = (j + 1) / 3.0f;
            B.bx(6, t, 1, 0x888880, 150, 300 + t / 2, -3.5f + j, M(Mat::Concrete));
            B.bx(5.9f, 0.025f, 0.1f, 0xd9c34a, 150, 300 + t + 0.012f, -3.5f + j - 0.45f, M(Mat::Plain));
        }
        B.bx(6, 4, 4, 0x888880, 150, 302, 10, M(Mat::Concrete));
        // green-painted lower walls (classic soviet stairwell)
        for (float x : {147.28f, 152.72f}) {
            B.bx(0.06f, 1.7f, 8.4f, 0x3f6b5a, x, 300.85f, -7.8f, M(Mat::PaintedMetal));
            B.bx(0.06f, 1.7f, 4, 0x3f6b5a, x, 304.85f, 10, M(Mat::PaintedMetal));
        }
        // mailboxes
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 4; c++) B.bx(0.1f, 0.24f, 0.3f, 0x5d7a8c, 147.35f, 301.15f + r * 0.27f, -11.2f + c * 0.33f, M(Mat::PaintedMetal));
        BoundingBox d1 = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, 150, 305.1f, 11.7f, M(Mat::Wood));
        B.ac(d1, "Дверь в квартиру", [&g]() { g.tp("ap", 100, 2.5f, 0); });
        B.label(0.24f, 0.13f, 0.02f, 150.95f, 305.4f, 11.64f, tex::signMaterial("42", Color{221, 221, 221, 255}, Color{34, 34, 34, 255}, 64, 32, false));
        BoundingBox d2 = B.bx(1.2f, 2.2f, 0.12f, 0x5a3a1e, 150, 301.1f, -11.7f, M(Mat::Wood));
        B.ac(d2, "Открыть дверь и выйти на улицу", [&g]() { g.tp("out", -20, -24.5f, PI); });
        for (float z : {-7.f, 7.f}) B.light({150, 306.5f, z}, {1, 0.9f, 0.72f}, 0.8f, 16);
        B.light({150, 302.5f, -9}, {1, 0.9f, 0.72f}, 0.6f, 10);
        B.finish();
    }
}

}  // namespace game
