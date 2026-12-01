// Procedural bomb shelters (port of the original shelter()): surface hatch with a 7-bar
// grille, a long ladder down to y = -50, a corridor with rooms on both sides (technical
// room with FVU + generator + light switch, civil-defence storage with gas-mask crates,
// classroom, water tanks, dormitory, med bay, canteen, storage, radio room, workshop,
// toilets, empty rooms), loot, hazards.
#include "game/builders.h"
#include <algorithm>
#include "game/game.h"
#include "game/items.h"
#include "game/zone_builder.h"
#include "gfx/weather.h"
#include "core/sfx.h"
#include "models/models.h"
#include "raymath.h"
#include "tex/texgen.h"
#include <cmath>
#include <map>
#include <memory>

namespace game {
using gfx::Mat;
using models::hex;
static gfx::MatId M(Mat m) { return (gfx::MatId)m; }
static constexpr float UY = -50;
static float rnd01Range(Game& g, float a, float b) { return a + g.rand01() * (b - a); }

static const char* kLabel(const std::string& t) {
    static const std::map<std::string, const char*> L = {
        {"tech", "ТЕХНИЧЕСКАЯ"}, {"gm", "СКЛАД ГО"}, {"class", "КЛАСС"}, {"water", "ВОДА"}, {"store", "СКЛАД"}, {"radio", "РАДИОРУБКА"},
        {"workshop", "МАСТЕРСКАЯ"}, {"sleep", "СПАЛЬНЯ"}, {"kitchen", "СТОЛОВАЯ"}, {"med", "МЕДПУНКТ"}, {"toilet", "САНУЗЕЛ"}, {"empty", "КОМНАТА"}};
    auto it = L.find(t);
    return it == L.end() ? "КОМНАТА" : it->second;
}
static unsigned floorColor(const std::string& t) {
    static const std::map<std::string, unsigned> F = {{"tech", 0x2a2a2a}, {"gm", 0x3a3a30}, {"class", 0x5a4630}, {"water", 0x2a3a42}, {"store", 0x3a3a3a},
                                                      {"radio", 0x30363a}, {"workshop", 0x35302a}, {"sleep", 0x3a4048}, {"kitchen", 0x4a4a44},
                                                      {"med", 0x6a6e6e}, {"toilet", 0x4a5a5a}, {"empty", 0x33302c}};
    auto it = F.find(t);
    return it == F.end() ? 0x33302c : it->second;
}

// Loot table of the original lt(): one-shot search spots. Extended with artifacts (rarity by
// shelter tier and the «Барахольщик» perk), batteries, bandages and anti-radiation pills.
void Game::shelterLoot(const std::string& hint) {
    if (full()) return;
    Shelter* S = curShelter();
    int tier = S ? S->tier : 0;
    if (S) S->searched++;
    stat("searched");
    addXp(4);
    float luck = hasPerk("scavenger") ? 1.6f : 1.0f;
    bool rich = hint.find("Верстак") != std::string::npos || hint.find("Ящик") != std::string::npos;
    if (rand01() < (0.07f + tier * 0.03f) * luck * (rich ? 1.4f : 1.0f)) {
        std::string a = items::rollArtifact(rand01(), tier, luck);
        addItem(a);
        int r = items::rarity(a);
        msg("Находка! " + a + " · " + items::rarityName(r));
        if (r >= items::Rare) fx.shake = std::max(fx.shake, 0.05f);
        return;
    }
    for (int attempt = 0; attempt < (hasPerk("scavenger") ? 2 : 1); attempt++) {
        float q = rand01();
        if (q < 0.015f && inv.bag.level < 3) {
            inv.bag = {inv.bag.level + 1, rand01() < 0.5f ? 0 : 1 + randInt(0, 1)};
            msg("Нашёл рюкзак: " + std::string(items::bags()[inv.bag.level].name) + " (" + items::conditionLabel("Рюкзак", inv.bag.cond) + ")");
        } else if (q < 0.03f && !inv.has("Счётчик радиации")) { give("Счётчик радиации"); msg("Нашёл счётчик радиации!"); }
        else if (q < 0.06f && !inv.has("Фонарик")) { give("Фонарик", true); msg("Нашёл фонарик!"); }
        else if (q < 0.09f && !inv.has("Гаечный ключ")) { give("Гаечный ключ"); msg("Нашёл гаечный ключ"); }
        else if (q < 0.15f) { addItem("Аптечка"); msg("Нашёл аптечку"); }
        else if (q < 0.23f) { addItem("Батарейки"); msg("Нашёл батарейки"); }
        else if (q < 0.29f) { addItem("Бинт"); msg("Нашёл бинт"); }
        else if (q < 0.32f + tier * 0.02f) { addItem("Антирад"); msg("Нашёл антирад"); }
        else if (q < (rich ? 0.56f : 0.46f)) { std::string m = pick(items::materialPool()); addItem(m); msg("Нашёл материал: " + m); }
        else if (q < 0.64f) { std::string f = pick(items::foodNames()); addItem(f); msg("Нашёл: " + f); }
        else if (q < 0.8f) { int m = 5 + randInt(0, 29) + tier * 5; money += m; core::sfx::play(core::sfx::Id::Coin, 0.6f); msg("Нашёл " + std::to_string(m) + " грн"); }
        else { msg("Пусто: пыль и мусор"); continue; }
        break;
    }
}

namespace {

struct Room {
    char sd;          // 'N' or 'S'
    float xa, xb, za, zb, zw, dx, wd, rd;
    std::string t;
};

struct ShelterGen {
    Game& g;
    ZoneBuilder& B;
    Zone& Z;
    Shelter& S;
    float rnd(float a, float b) { return a + g.rand01() * (b - a); }
    int ri(int a, int b) { return g.randInt(a, b); }

    BoundingBox Bq(float w, float h, float d, unsigned c, float x, float y, float z, bool col, gfx::MatId m = M(Mat::Grain)) {
        BoundingBox b = B.bx(w, h, d, c, x, UY + y + h / 2, z, m);
        if (col) B.wl(b);
        return b;
    }
    BoundingBox Cm(float r, float h, unsigned c, float x, float y, float z, bool col, gfx::MatId m = M(Mat::RustMetal)) {
        B.mb.mat(m);
        B.mb.cylinder({x, UY + y + h / 2, z}, r, r, h, hex(c), 14);
        if (col) B.rect(x - r, x + r, z - r, z + r);
        return boxAt(x, UY + y + h / 2, z, 2 * r, h, 2 * r);
    }
    void lootSpot(const BoundingBox& b, const std::string& hint) {
        auto used = std::make_shared<bool>(false);
        Game* gp = &g;
        bool bench = hint.find("Верстак") != std::string::npos;
        auto id = std::make_shared<int>(-1);
        *id = B.ac(b, hint, [gp, used, hint, bench, id]() {
            if (*used && bench) return gp->openWorkbench();
            if (*used) return gp->msg("Уже обыскано");
            if (gp->inv.isFull()) { gp->full(); return; }
            *used = true;
            gp->shelterLoot(hint);
            if (Interactable* a = gp->world.interact(*id)) a->hint = bench ? "Верстак: работать (крафт)" : "Обыскано";
        });
    }
    void crate(float x, float y, float z, std::vector<std::string> L) {
        unsigned sd = (unsigned)g.randInt(0, 7);
        B.mb.push();
        B.mb.translate(x, y, z);
        models::crateBody(B.mb, sd);
        B.mb.pop();
        // lid prop (animated) + contents (hidden until opened)
        const gfx::MeshSet* lid = &models::cached("crateLid", [](models::MeshBuilder& mb) { models::crateLid(mb, 1); });
        int lidId = g.world.addProp(Z.id, lid, MatrixTranslate(x, y + 0.37f, z - 0.4f));
        Prop* lp = g.world.prop(lidId);
        lp->isLid = true;
        lp->pos = {x, y + 0.37f, z - 0.4f};
        std::vector<std::pair<int, std::string>> contents;
        for (size_t i = 0; i < L.size(); i++) {
            const gfx::MeshSet* ms = models::itemModel(L[i]);
            float ix = x - 0.62f + i * 0.2f;
            Matrix xf = items::isMask(L[i]) ? MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -0.45f, 0), MatrixMultiply(MatrixScale(0.5f, 0.5f, 0.5f), MatrixRotateX(-PI / 2))), MatrixTranslate(ix, y + 0.17f, z - 0.02f))
                                              : MatrixTranslate(ix, y + 0.08f, z - 0.02f);
            int pid = ms ? g.world.addProp(Z.id, ms, xf) : -1;
            if (pid >= 0) g.world.prop(pid)->visible = false;
            contents.push_back({pid, L[i]});
        }
        Game* gp = &g;
        std::string zoneId = Z.id;
        auto lidAct = std::make_shared<int>(0);
        *lidAct = B.ac(boxAt(x, y + 0.3f, z, 1.4f, 0.5f, 0.8f), "Ящик ПРОТИВОГАЗЫ: открыть", [gp, lidId, contents, x, y, z, zoneId, lidAct]() {
            gp->world.removeInteract(*lidAct);
            if (Prop* p = gp->world.prop(lidId)) p->lidTarget = -1.9f;
            gp->stat("crates");
            gp->addXp(10, "Ящик");
            gp->sv.noise = std::max(gp->sv.noise, 0.5f);
            core::sfx::play(core::sfx::Id::Door, 0.4f, 1.6f);
            for (size_t i = 0; i < contents.size(); i++) {
                int pid = contents[i].first;
                std::string n = contents[i].second;
                if (Prop* p = gp->world.prop(pid)) p->visible = true;
                float ix = x - 0.62f + i * 0.2f;
                auto self = std::make_shared<int>(0);
                *self = gp->world.addInteract(zoneId, boxAt(ix, y + 0.17f, z - 0.02f, 0.2f, 0.3f, 0.5f), n + " (взять)", [gp, pid, n, self]() {
                    if (gp->full()) return;
                    gp->world.removeProp(pid);
                    gp->world.removeInteract(*self);
                    gp->addItem(n);
                    if (items::isMask(n)) { gp->stat("masks"); gp->contractEvent(ContractKind::Masks); }
                    gp->msg("Взято: " + n);
                });
            }
        });
    }
};

}  // namespace

void Game::generateShelters(unsigned) {
    shelters.clear();
    std::vector<Rect2> NG = noGo;
    for (Rect2 r : std::vector<Rect2>{{-200, 200, -22, 12}, {-70, 70, 12, 37}, {-135, 120, -40, -22}, {-125, 105, -78, -62}, {-115, 115, 62, 78}}) NG.push_back(r);
    auto hit = [](const Rect2& a, const Rect2& b) { return a.x0 < b.x1 && a.x1 > b.x0 && a.z0 < b.z1 && a.z1 > b.z0; };
    std::vector<Rect2> footprints;
    ZoneBuilder surface(world, "out");
    for (int i = 0; i < 5; i++) {
        float k = 1;
        bool ok = false;
        while (!ok) {
            auto q = [&](float v) { return std::round(v * k); };
            float A = q(46 + rand01() * 16), Bw = q(46 + rand01() * 16), rdN = q(17 + rand01() * 5), rdS = q(17 + rand01() * 5);
            for (int t = 0; t < 800 && !ok; t++) {
                float sx = std::round((rand01() - 0.5f) * 340), sz = std::round((rand01() - 0.5f) * 340);
                Rect2 Rb{sx - 4, sx + 4, sz - 1, sz + 8}, F{sx - A - 4, sx + Bw + 4, sz - rdN - 4, sz + 6 + rdS + 4};
                if (std::fabs(sx) > 175 || std::fabs(sz) > 172) continue;
                bool bad = false;
                for (auto& r : NG) if (hit(r, Rb)) bad = true;
                for (auto& f : footprints) if (hit(f, F)) bad = true;
                if (bad) continue;
                ok = true;
                footprints.push_back(F);

                Shelter S;
                S.index = i;
                S.zone = "s" + std::to_string(i);
                S.x = sx;
                S.z = sz;
                shelters.push_back(S);
                Shelter& SH = shelters.back();
                float x0 = sx - A, x1 = sx + Bw, zN = sz - rdN, zc1 = sz + 6, zS = zc1 + rdS;
                Zone& Z = world.addZone(SH.zone, {x0, x1, zN, zS}, UY, ZoneKind::Dark);
                Z.shelter = i;

                // ---------- surface: entrance block, hatch, bars
                {
                    float bw = 4 + rand01() * 2.8f, bh = 2.3f + rand01() * 1.0f;
                    const unsigned bc[7] = {0x7b6a5a, 0x6a7a6a, 0x8a7a62, 0x6a6a7e, 0x7e5a52, 0x5f6f7a, 0x8a8a78};
                    surface.mb.push();
                    surface.mb.translate(sx, 0, sz + 2.4f);
                    models::shelterEntrance(surface.mb, bw, bh, hex(bc[randInt(0, 6)]));
                    surface.mb.pop();
                    surface.rect(sx - bw / 2, sx + bw / 2, sz + 0.8f, sz + 4.0f);
                    int si = i;
                    Game* gp = this;
                    surface.ac(boxAt(sx, 0.8f, sz + 4.05f, 2.8f, 1.6f, 0.3f), "Люк бомбоубежища", [gp, si]() {
                        Shelter& s = gp->shelters[si];
                        if (s.bars > 0) return gp->msg("Люк закрыт решёткой — сними все прутья ключом");
                        if (!gp->player.crouch) return gp->msg("Нужно присесть — нажми «Присесть»");
                        gp->descend(si, 1);
                    });
                    const gfx::MeshSet* barMesh = &models::cached("bar", [](models::MeshBuilder& mb) { models::bar(mb); });
                    for (int b = 0; b < 7; b++) {
                        float bx = sx - 1.2f + b * 0.4f;
                        int pid = world.addProp("out", barMesh, MatrixTranslate(bx, 0.8f, sz + 4.2f));
                        world.prop(pid)->pos = {bx, 0.8f, sz + 4.2f};
                        SH.barProps.push_back(pid);
                        int aid = world.addInteract("out", boxAt(bx, 0.8f, sz + 4.2f, 0.3f, 1.6f, 0.3f), "Прут решётки", [gp, si, b]() {
                            Shelter& s = gp->shelters[si];
                            if (gp->hand == "Лом") {
                                if (gp->cond("Лом") > 2) return gp->msg("Лом сломан — почини в БТА");
                                gp->wearItem("Лом", 0.2f);
                                for (size_t k = 0; k < s.barActs.size(); k++) {
                                    gp->world.removeInteract(s.barActs[k]);
                                    if (Prop* p = gp->world.prop(s.barProps[k])) if (p->fallT < 0) p->fallT = 0;
                                }
                                s.bars = 0;
                                gp->stat("crowbar");
                                core::sfx::play(core::sfx::Id::Door, 0.8f);
                                gp->addXp(5);
                                return gp->msg("Ломом решётку сорвало целиком! Присядь и залезай в люк");
                            }
                            if (!gp->inv.has("Гаечный ключ")) return gp->msg("Нужен гаечный ключ — купи в БТА");
                            if (gp->hand != "Гаечный ключ") return gp->msg("Возьми ключ в руку: «Рюкзак»");
                            if (gp->cond("Гаечный ключ") > 2) return gp->msg("Ключ сломан — почини в БТА");
                            gp->world.removeInteract(s.barActs[b]);
                            if (Prop* p = gp->world.prop(s.barProps[b])) p->fallT = 0;
                            s.bars--;
                            gp->stat("bars");
                            core::sfx::play(core::sfx::Id::Hit, 0.4f, 1.5f);
                            gp->wearItem("Гаечный ключ", 0.12f);
                            gp->msg(s.bars ? "Прут отвалился. Осталось: " + std::to_string(s.bars) : std::string("Решётка снята! Присядь и залезай в люк"));
                        });
                        SH.barActs.push_back(aid);
                    }
                }

                // ---------- underground
                ZoneBuilder B(world, SH.zone);
                ShelterGen G{*this, B, Z, SH};
                // textures agent glue: dedicated shelter wall (oil paint + whitewash) / floor (puddles) materials
                const gfx::MatId wallMat = tex::mat((i % 2) ? tex::Surf::ShelterWallBlue : tex::Surf::ShelterWall);
                const gfx::MatId floorMat = tex::mat(tex::Surf::ShelterFloor);
                B.roomShell((x0 + x1) / 2, (zN + zS) / 2, UY, x1 - x0, zS - zN, 4, 0xb4b4b0, 0x9a9a96, wallMat, floorMat);
                // ladder + exit sign
                B.mb.push();
                B.mb.translate(sx, UY, sz + 4.2f);
                models::ladder(B.mb, 6);
                B.mb.pop();
                {
                    BoundingBox ex = B.label(1.6f, 0.7f, 0.05f, sx, UY + 2.3f, sz + 3.9f, tex::signMaterial("↑ ВЫХОД", Color{17, 51, 34, 255}, Color{119, 255, 119, 255}, 384, 128, true));
                    int si = i;
                    Game* gp = this;
                    int aid = B.ac(boxAt(sx, UY + 1.8f, sz + 4.0f, 1.6f, 3.6f, 0.6f), "Подняться по лестнице", [gp, si]() {
                        if (!gp->weld.active) return gp->descend(si, -1);
                        gp->weld.hits++;
                        gp->msg("Бум! Дверь поддаётся: " + std::to_string(gp->weld.hits) + "/12");
                        if (gp->weld.hits >= 12) { gp->weld.active = false; gp->msg("Дверь выбита!"); }
                    });
                    world.interact(aid)->exitLadder = true;
                    (void)ex;
                }
                const unsigned T0 = 0x555050;
                auto Wl = [&](float xa, float xb, float za, float zb) {
                    B.wl(B.bx(std::max(xb - xa, 0.4f), 4, std::max(zb - za, 0.4f), 0xb4b4b0, (xa + xb) / 2, UY + 2, (za + zb) / 2, wallMat));
                };
                std::vector<Room> rooms;
                for (char sd : {'N', 'S'}) {
                    float x = x0;
                    float za = sd == 'N' ? zN : zc1, zb = sd == 'N' ? sz : zS, zw = sd == 'N' ? sz : zc1;
                    while (x < x1 - 0.5f) {
                        float wd = (float)G.ri(8, 13);
                        if (x1 - (x + wd) < 8) wd = x1 - x;
                        float xe = x + wd;
                        rooms.push_back({sd, x, xe, za, zb, zw, x + wd / 2, wd, zb - za, ""});
                        if (xe < x1 - 0.1f) Wl(xe - 0.2f, xe + 0.2f, za, zb);
                        Wl(x, x + wd / 2 - 1.2f, zw - 0.2f, zw + 0.2f);
                        Wl(x + wd / 2 + 1.2f, xe, zw - 0.2f, zw + 0.2f);
                        x = xe;
                    }
                }
                std::vector<Room*> Ns, Ss;
                for (auto& r : rooms) (r.sd == 'N' ? Ns : Ss).push_back(&r);
                Room* tech = Ns[randInt(0, (int)Ns.size() - 1)];
                tech->t = "tech";
                std::vector<Room*> gms;
                for (auto* r : Ns) if (r != tech) gms.push_back(r);
                if (!gms.empty()) gms[randInt(0, (int)gms.size() - 1)]->t = "gm";
                const std::vector<std::string> nt = {"gm", "class", "water", "store", "radio", "workshop", "sleep", "kitchen"};
                const std::vector<std::string> st = {"class", "water", "sleep", "med", "kitchen", "store", "toilet", "class", "sleep", "radio", "workshop", "empty"};
                for (auto* r : Ns) if (r->t.empty()) r->t = pick(nt);
                for (auto* r : Ss) r->t = pick(st);

                std::vector<std::string> maskKinds;
                for (auto& [n, p] : items::maskPrices()) maskKinds.push_back(n);
                for (auto& q : rooms) SH.rooms.push_back({q.xa, q.xb, q.za, q.zb, q.t, q.sd});
                for (auto& q : rooms) {
                    const char sd = q.sd;
                    const float xa = q.xa, xb = q.xb, za = q.za, zb = q.zb, zw = q.zw, dx = q.dx, wd = q.wd, rd = q.rd;
                    auto X = [&](float u) { return xa + u; };
                    auto Zv = [&](float v) { return sd == 'N' ? za + v : zb - v; };
                    float pz = zw + (sd == 'N' ? 0.23f : -0.23f);
                    const std::string& t = q.t;
                    G.Bq(wd - 0.6f, 0.02f, rd - 0.6f, floorColor(t), (xa + xb) / 2, 0, (za + zb) / 2, false, M(Mat::Concrete));
                    G.Bq(1.2f, 0.07f, 0.25f, 0x555a55, (xa + xb) / 2, 3.9f, (za + zb) / 2, false, M(Mat::Plain));
                    G.Bq(2.4f, 1.3f, 0.4f, T0, dx, 2.7f, zw, false, M(Mat::Concrete));
                    for (int k : {-1, 1}) G.Bq(0.12f, 2.7f, 0.5f, 0x3a3028, dx + k * 1.26f, 0, zw, false, M(Mat::PaintedMetal));
                    B.label(1.7f, 0.4f, 0.05f, dx, UY + 3.0f, pz, tex::signMaterial(kLabel(t), Color{42, 42, 34, 255}, Color{216, 200, 144, 255}, 192, 64, false));
                    // light for this room (used once the generator light is on)
                    Z.lights.push_back({{(xa + xb) / 2, UY + 3.6f, (za + zb) / 2}, {1.0f, 0.92f, 0.75f}, 1.0f, std::max(wd, rd) * 0.9f});

                    if (t == "tech") {
                        float fx = X(3), fz = Zv(1);
                        B.mb.push();
                        B.mb.translate(fx, UY, fz);
                        if (sd == 'S') B.mb.rotateY(PI);
                        models::fvu(B.mb);
                        B.mb.pop();
                        B.rect(fx - 1.2f, fx + 1.2f, fz - 0.5f, fz + 0.5f);
                        int si = i;
                        Game* gp = this;
                        float vz = fz + (sd == 'N' ? 0.6f : -0.6f);
                        B.ac(boxAt(fx, UY + 1.1f, vz, 0.6f, 0.6f, 0.3f), "ФВУ: крутить вентиль", [gp, si]() {
                            Shelter& s = gp->shelters[si];
                            if (s.fvuTried) return gp->msg("Вентиль уже трогали");
                            s.fvuTried = true;
                            if (gp->rand01() < 0.3f) {
                                for (int k = 0; k < 3; k++) gp->inv.add("Фильтр");
                                gp->msg("Вентиль выдержал! ФВУ запустилась, в ней лежали 3 фильтра");
                                gp->addXp(25, "ФВУ");
                            } else if (gp->maskProtects()) {
                                gp->wearItem(gp->worn, 0.7f);
                                gp->sv.filter = std::max(0.0f, gp->sv.filter - 35);
                                gp->msg("Вентиль сгнил, пошёл пар! Противогаз тебя спас (фильтр −35%)");
                            } else {
                                gp->msg("Вентиль сгнил, пошёл едкий пар! Надо было надеть противогаз", 4);
                                gp->damage(45, "Вентиль оказался гнилым. Пошёл пар, и ты не успел выбраться.");
                            }
                        });
                        float gx = X(wd - 1.7f), gz = Zv(3.2f);
                        B.mb.push();
                        B.mb.translate(gx, UY, gz);
                        if (sd == 'S') B.mb.rotateY(PI);
                        models::generator(B.mb);
                        B.mb.pop();
                        B.rect(gx - 0.8f, gx + 0.8f, gz - 0.5f, gz + 0.5f);
                        float lx = sd == 'S' ? gx + 0.85f : gx - 0.85f;
                        B.ac(boxAt(lx, UY + 0.9f, gz, 0.3f, 0.5f, 0.5f), "Генератор: запустить", [gp, si]() {
                            Shelter& s = gp->shelters[si];
                            if (s.generator) return gp->msg(s.generator == 1 ? "Генератор уже работает" : "Генератор сломан");
                            core::sfx::play(core::sfx::Id::Door, 0.6f, 0.7f);
                            gp->sv.noise = std::max(gp->sv.noise, 1.0f);
                            if (gp->rand01() < (gp->hasPerk("electric") ? 0.6f : 0.3f)) {
                                s.generator = 1;
                                gp->stat("generators");
                                gp->addXp(20, "Генератор");
                                gp->msg("Генератор заработал! Включи свет выключателем в технической комнате");
                            }
                            else { s.generator = 2; gp->msg("Генератор заискрил и сломался. Света не будет"); }
                        });
                        BoundingBox sw = G.Bq(0.1f, 0.4f, 0.3f, 0xdddddd, X(0.3f), 1.2f, Zv(rd - 2.2f), false, M(Mat::Plain));
                        std::string zid = SH.zone;
                        B.ac(sw, "Выключатель света", [gp, si, zid]() {
                            Shelter& s = gp->shelters[si];
                            if (s.generator != 1) return gp->msg(s.generator == 2 ? "Генератор сломан, света нет" : "Нет электричества. Сначала запусти генератор");
                            Zone* z = gp->world.zone(zid);
                            z->lit = !z->lit;
                            gp->msg(z->lit ? "Свет включён" : "Свет выключен");
                        });
                        G.Cm(0.3f, 0.9f, 0x2a4a2a, X(wd - 1), 0, Zv(rd - 2), true);
                        G.Cm(0.3f, 0.9f, 0x7a2a1a, X(wd - 1.8f), 0, Zv(rd - 1.8f), true);
                    } else if (t == "gm") {
                        int un = std::max(1, (int)std::floor((wd - 1) / 4));
                        for (int k = 0; k < un; k++) {
                            float x = X((wd - un * 3.6f) / 2 + 1.8f + k * 3.6f), z = Zv(0.9f);
                            std::vector<std::string> L;
                            for (int j = 2 + randInt(0, 3); j > 0; j--) L.push_back(pick(maskKinds));
                            if (rand01() < 0.5f) L.push_back("Фильтр");
                            if (rand01() < 0.3f) L.push_back("Аптечка");
                            if (L.size() > 7) L.resize(7);
                            B.wl(B.bx(3.6f, 0.12f, 1.2f, 0x6a4a2a, x, UY + 1, z, M(Mat::Wood)));
                            B.bx(3.6f, 0.12f, 1.2f, 0x6a4a2a, x, UY + 2.1f, z, M(Mat::Wood));
                            B.bx(0.1f, 2.4f, 0.1f, 0x5a3a1e, x - 1.8f, UY + 1.2f, z + 0.5f, M(Mat::Wood));
                            G.crate(x, UY + (rand01() < 0.4f ? 0.02f : 1.06f), z, L);
                        }
                    } else if (t == "class") {
                        float bw = std::min(wd - 2, 6.0f);
                        B.label(bw, 1.3f, 0.06f, X(wd / 2), UY + 1.75f, Zv(0.35f), tex::blackboardMaterial((unsigned)randInt(0, 3)));
                        BoundingBox td = G.Bq(1.6f, 0.8f, 0.7f, 0x6a4a2a, X(wd / 2), 0, Zv(1.5f), true, M(Mat::Wood));
                        G.lootSpot(td, "Учительский стол: обыскать");
                        int cl = std::max(1, std::min(3, (int)std::floor((wd - 2) / 2.2f))), rw = std::max(1, std::min(3, (int)std::floor((rd - 3.2f) / 1.8f)));
                        for (int c = 0; c < cl; c++)
                            for (int v = 0; v < rw; v++)
                                if (rand01() < 0.85f) {
                                    float u = (wd - (cl - 1) * 2.2f) / 2 + c * 2.2f, vv = 3 + v * 1.8f;
                                    B.mb.push();
                                    B.mb.translate(X(u), UY, Zv(vv));
                                    if (sd == 'N') B.mb.rotateY(PI);
                                    models::schoolDesk(B.mb);
                                    B.mb.pop();
                                    B.rect(X(u) - 0.45f, X(u) + 0.45f, Zv(vv) - 0.2f, Zv(vv) + 0.2f);
                                }
                    } else if (t == "water") {
                        int ntk = std::max(2, std::min(4, (int)std::floor(wd / 3)));
                        for (int k = 0; k < ntk; k++) {
                            float tx = X((wd / ntk) * (k + 0.5f)), tz = Zv(1.6f);
                            B.mb.push();
                            B.mb.translate(tx, UY, tz);
                            if (sd == 'S') B.mb.rotateY(PI);
                            models::waterTank(B.mb);
                            B.mb.pop();
                            B.rect(tx - 0.9f, tx + 0.9f, tz - 0.9f, tz + 0.9f);
                            auto used = std::make_shared<bool>(false);
                            Game* gp = this;
                            B.ac(boxAt(tx, UY + 0.6f, Zv(2.6f), 0.4f, 0.4f, 0.5f), "Бак с водой: открыть кран", [gp, used]() {
                                if (*used) return gp->msg("Кран уже пуст");
                                if (gp->full()) return;
                                *used = true;
                                float q = gp->rand01();
                                if (q < 0.6f) {
                                    int k = 1 + gp->randInt(0, 1);
                                    for (int j = 0; j < k; j++) gp->addItem("Вода");
                                    gp->msg("Набрал воды: " + std::to_string(k) + " шт.");
                                } else if (q < 0.85f) gp->msg("Бак пуст. Только ржавая жижа на дне");
                                else gp->msg("Кран сорвало, вода хлещет, но набрать нечего");
                            });
                            G.Bq(1.6f, 0.02f, 1.2f, 0x1a2a36, tx, 0.02f, Zv(3.2f), false, M(Mat::Water));
                        }
                        for (int k = 0; k < 3; k++) {
                            B.mb.push();
                            float bx_ = X(rnd01Range(*this, 1, wd - 1)), bz_ = Zv(rnd01Range(*this, 4.5f, rd - 2));
                            B.mb.translate(bx_, UY, bz_);
                            models::barrel(B.mb, hex(pick(std::vector<unsigned>{0x7a2a1a, 0x2a4a6a, 0x4a4a2a})));
                            B.mb.pop();
                            B.rect(bx_ - 0.35f, bx_ + 0.35f, bz_ - 0.35f, bz_ + 0.35f);
                        }
                    } else if (t == "sleep") {
                        int nb = std::max(2, std::min(5, (int)std::floor((wd - 1) / 2)));
                        for (int k = 0; k < nb; k++) {
                            float bxx = X(1.3f + k * ((wd - 2.6f) / (nb - 1))), bz = Zv(2.2f);
                            B.mb.push();
                            B.mb.translate(bxx, UY, bz);
                            models::bunkBed(B.mb, hex(pick(std::vector<unsigned>{0x5a6a4a, 0x6a4a4a, 0x4a5a6a, 0x7a7a6a})));
                            B.mb.pop();
                            B.rect(bxx - 0.42f, bxx + 0.42f, bz - 0.95f, bz + 0.95f);
                        }
                        for (float u : {0.45f, wd - 0.45f}) {
                            B.mb.push();
                            B.mb.translate(X(u), UY, Zv(rd - 1));
                            if (sd == 'S') B.mb.rotateY(PI);
                            models::locker(B.mb);
                            B.mb.pop();
                            BoundingBox lb = boxAt(X(u), UY + 0.95f, Zv(rd - 1), 0.5f, 1.9f, 0.5f);
                            B.wl(lb);
                            G.lootSpot(lb, "Шкафчик: обыскать");
                        }
                    } else if (t == "med") {
                        for (int k = 0; k < 3; k++)
                            if (k * 2.6f + 2 < wd - 1) {
                                B.mb.push();
                                B.mb.translate(X(1.5f + k * 2.6f), UY, Zv(2.2f));
                                models::medBed(B.mb);
                                B.mb.pop();
                                B.rect(X(1.5f + k * 2.6f) - 0.45f, X(1.5f + k * 2.6f) + 0.45f, Zv(2.2f) - 0.95f, Zv(2.2f) + 0.95f);
                            }
                        BoundingBox cb = G.Bq(1.2f, 1.8f, 0.5f, 0xe0e0dc, X(wd - 1), 0, Zv(0.5f), true, M(Mat::PaintedMetal));
                        auto used = std::make_shared<bool>(false);
                        Game* gp = this;
                        B.ac(cb, "Аптечный шкаф: открыть", [gp, used]() {
                            if (*used) return gp->msg("Шкаф пуст");
                            *used = true;
                            if (gp->rand01() < 0.6f) { gp->addItem("Аптечка"); gp->msg("В шкафу аптечка!"); }
                            else gp->msg("Только пустые склянки и вата");
                        });
                    } else if (t == "kitchen") {
                        int ntb = wd > 10 ? 3 : 2;
                        for (int k = 0; k < ntb; k++) {
                            float u = 2.4f + k * ((wd - 4.8f) / (ntb - 1));
                            G.Bq(0.8f, 0.08f, 2.4f, 0x8a7a5a, X(u), 0.78f, Zv(rd / 2 + 0.5f), false, M(Mat::Wood));
                            G.Bq(0.6f, 0.78f, 2.2f, 0x3a2c1c, X(u), 0, Zv(rd / 2 + 0.5f), true, M(Mat::Wood));
                            for (float a : {-0.7f, 0.7f}) G.Bq(0.3f, 0.05f, 2.4f, 0x6a5a3a, X(u + a), 0.4f, Zv(rd / 2 + 0.5f), false, M(Mat::Wood));
                        }
                        G.Bq(1.8f, 0.9f, 0.7f, 0x888888, X(1.4f), 0, Zv(0.5f), true, M(Mat::RustMetal));
                        B.mb.push();
                        B.mb.translate(X(wd - 1.5f), UY, Zv(0.35f));
                        if (sd == 'S') B.mb.rotateY(PI);
                        models::canShelf(B.mb, (unsigned)randInt(0, 1000));
                        B.mb.pop();
                        BoundingBox shb = boxAt(X(wd - 1.5f), UY + 0.8f, Zv(0.35f), 2.2f, 1.6f, 0.4f);
                        B.wl(shb);
                        auto used = std::make_shared<bool>(false);
                        Game* gp = this;
                        B.ac(shb, "Полка с банками: обыскать", [gp, used]() {
                            if (*used) return gp->msg("Уже обыскано");
                            if (gp->full()) return;
                            *used = true;
                            if (gp->rand01() < 0.75f) {
                                std::string f = gp->pick(items::foodNames());
                                int k = 1 + gp->randInt(0, 1);
                                for (int j = 0; j < k; j++) gp->addItem(f);
                                gp->msg("Нашёл: " + f + " ×" + std::to_string(k));
                            } else gp->msg("Банки вздулись, всё испорчено");
                        });
                    } else if (t == "store") {
                        for (int k = 0; k < 7; k++) {
                            float w_ = rnd01Range(*this, 0.7f, 1.2f), h = rnd01Range(*this, 0.6f, 1.1f);
                            float bx_ = X(rnd01Range(*this, 1.2f, wd - 1.2f)), bz_ = Zv(rnd01Range(*this, 1, rd - 3));
                            BoundingBox o = G.Bq(w_, h, w_, pick(std::vector<unsigned>{0x8a6a3a, 0x7a5a2a, 0x6a5a4a}), bx_, 0, bz_, true, M(Mat::Wood));
                            if (rand01() < 0.5f) G.lootSpot(o, "Ящик: обыскать");
                        }
                        if (sd == 'N' && rand01() < 0.6f) {
                            std::vector<std::string> L;
                            for (int k = 1 + randInt(0, 2); k > 0; k--) L.push_back(pick(maskKinds));
                            G.crate(X(wd / 2), UY + 0.02f, Zv(rd - 2.5f), L);
                            B.rect(X(wd / 2) - 0.7f, X(wd / 2) + 0.7f, Zv(rd - 2.5f) - 0.4f, Zv(rd - 2.5f) + 0.4f);
                        }
                    } else if (t == "radio") {
                        B.mb.push();
                        B.mb.translate(X(wd / 2), UY, Zv(0.7f));
                        if (sd == 'S') B.mb.rotateY(PI);
                        models::radioStation(B.mb);
                        B.mb.pop();
                        BoundingBox rb = boxAt(X(wd / 2), UY + 0.6f, Zv(0.7f), 2.2f, 1.2f, 0.8f);
                        B.wl(rb);
                        Game* gp = this;
                        B.ac(rb, "Радиостанция: послушать", [gp]() {
                            gp->msg(gp->pick(std::vector<std::string>{"В эфире только треск и шипение…", "Сквозь шум: «…внимание всем… внимание…»",
                                                                       "Морзянка: три точки, три тире, три точки", "Тишина. Эфир давно мёртв"}));
                        });
                        G.Bq(2.6f, 0.9f, 1.4f, 0x3a4a3a, X(wd / 2), 0, Zv(rd - 3), true, M(Mat::PaintedMetal));
                        B.label(2.4f, 0.02f, 1.2f, X(wd / 2), UY + 0.91f, Zv(rd - 3), tex::signMaterial("ПЛАН ГО", Color{42, 58, 42, 255}, Color{204, 204, 153, 255}, 256, 128, false));
                    } else if (t == "workshop") {
                        B.mb.push();
                        B.mb.translate(X(wd / 2), UY, Zv(0.7f));
                        if (sd == 'S') B.mb.rotateY(PI);
                        models::workbenchShelter(B.mb);
                        B.mb.pop();
                        BoundingBox wb = boxAt(X(wd / 2), UY + 0.45f, Zv(0.7f), 2.6f, 0.9f, 0.8f);
                        B.wl(wb);
                        G.lootSpot(wb, "Верстак: обыскать");
                        G.Cm(0.4f, 1.1f, 0x3a4a3a, X(wd - 1.2f), 0, Zv(rd - 2.5f), true);
                        G.Bq(0.9f, 0.5f, 0.9f, 0x333333, X(1.2f), 0, Zv(rd - 2.5f), true, M(Mat::RustMetal));
                    } else if (t == "toilet") {
                        int ns = std::max(2, std::min(4, (int)std::floor((wd - 2) / 2)));
                        float stw = (wd - 2) / ns;
                        for (int k = 0; k < ns; k++) {
                            float u = 1 + k * stw + stw / 2;
                            G.Bq(0.06f, 1.8f, 1.5f, 0x5a6a6a, X(u - stw / 2), 0, Zv(1.1f), true, M(Mat::PaintedMetal));
                            B.mb.push();
                            B.mb.translate(X(u), UY, Zv(0.5f));
                            models::toiletStall(B.mb);
                            B.mb.pop();
                        }
                        G.Bq(0.06f, 1.8f, 1.5f, 0x5a6a6a, X(1 + ns * stw), 0, Zv(1.1f), true, M(Mat::PaintedMetal));
                        for (int k = 0; k < 2; k++) G.Bq(0.6f, 0.15f, 0.45f, 0xe8e8e8, X(wd - 1.5f - k), 0.85f, Zv(rd - 0.5f), false, M(Mat::WallTiles));
                    } else {
                        for (int k = 0; k < 8; k++) {
                            BoundingBox o = G.Bq(rnd01Range(*this, 0.3f, 1.1f), rnd01Range(*this, 0.2f, 0.8f), rnd01Range(*this, 0.3f, 1),
                                                 pick(std::vector<unsigned>{0x555050, 0x4a4640, 0x6a655c}), X(rnd01Range(*this, 1, wd - 1)), 0,
                                                 Zv(rnd01Range(*this, 0.5f, rd - 3)), true, M(Mat::Concrete));
                            if (k == 0) G.lootSpot(o, "Груда мусора: порыться");
                        }
                    }
                }
                // corridor: yellow line, pipes, lamps, hermetic doors
                {
                    float cx = (x0 + x1) / 2, len = x1 - x0;
                    G.Bq(len, 0.02f, 0.18f, 0xc8a030, cx, 0.02f, sz + 3, false, M(Mat::Plain));
                    for (float zz : {sz + 0.3f, sz + 5.7f}) {   // pipe runs on brackets (models::pipeRun)
                        B.mb.push();
                        B.mb.translate(cx, UY + 3.55f, zz);
                        if (zz > sz + 3) B.mb.rotateY(PI);
                        models::pipeRun(B.mb, len - 1, 2, hex(pick(std::vector<unsigned>{0x6a4a3a, 0x4a5a6a, 0x6a6a60})));
                        B.mb.pop();
                    }
                    B.mb.push();
                    B.mb.translate(cx, UY + 4.0f, sz + 1.0f);
                    models::cableTray(B.mb, len - 1);
                    B.mb.pop();
                    for (float x = x0 + 3; x < x1 - 1; x += 6) {
                        B.mb.push();
                        B.mb.translate(x, UY + 4.0f, sz + 3);
                        models::cageLamp(B.mb, false);
                        B.mb.pop();
                        if (((int)(x - x0) / 6) % 2 == 0) Z.lights.push_back({{x, UY + 3.6f, sz + 3}, {1.0f, 0.92f, 0.75f}, 0.9f, 10});
                    }
                    for (auto [x, d] : {std::pair{x0 + 0.45f, 1.f}, {x1 - 0.45f, -1.f}}) {
                        B.mb.push();
                        B.mb.translate(x, UY, sz + 3);
                        if (d < 0) B.mb.rotateY(PI);
                        models::hermeticDoor(B.mb);
                        B.mb.pop();
                        B.label(0.04f, 0.5f, 1.4f, x + d * 0.15f, UY + 2.2f, sz + 3, tex::signMaterial("ГЕРМОДВЕРЬ", Color{34, 34, 51, 255}, Color{204, 204, 153, 255}, 192, 64, false));
                    }
                }
                B.finish();
            }
            k *= 0.88f;
        }
    }
    surface.finish();
}

void Game::descend(int si, int dir) {
    Shelter& S = shelters[si];
    descent = {true, 0, dir > 0 ? 1.2f : UY + 1.7f, dir > 0 ? UY + 1.7f : 1.5f, dir, si};
    busy = true;
    player.crouch = false;
    fade.active = false;
    message.clear();
    player.pos = {S.x, descent.a, S.z + 4.2f};
}

void Game::arrive(int dir) {
    Shelter& S = shelters[descent.shelter];
    descent.active = false;
    if (dir > 0) {
        zone = S.zone;
        weld = {};
        weld.timer = rand01() < 0.05f ? 20 + rand01() * 40 : -1;
        player.place(S.x, UY, S.z + 1.5f, 0);
        busy = false;
        msg(lightWorks() ? "Темно. Свети фонариком на то, что ищешь" : "Темно. Без фонарика почти ничего не видно");
        spawnRats(S);
        if (rand01() < 0.03f + S.tier * 0.05f) spawnDigger(S);
        onShelterEntered(S);
        storyEnterShelter(S);
    } else {
        zone = "out";
        weld = {};
        weld.timer = -1;
        killDigger();
        clearRats();
        stat("trips");
        addXp(10, "Вылазка");
        player.place(S.x, 0, S.z + 6.5f, 0);
        if (cop.on && std::hypot(S.x - cop.x, S.z - cop.z) < 30) {
            gameOver("Полицейский увидел, как ты лазишь в убежище, и арестовал тебя.");
            return;
        }
        if (rand01() < 0.03f) gameOver("Бабушка с лавки заметила тебя и вызвала Чопов.");
        else { busy = false; msg("Бабушки на лавках тебя не заметили. В этот раз."); }
    }
}

}  // namespace game
