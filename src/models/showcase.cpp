// Model line-ups for close-up inspection (model viewer / screenshot scene). See models.h.
#include "models/models.h"
#include <functional>
#include "models/detail.h"

namespace models {
using gfx::Mat;
using detail::kPi;

static void ground(MeshBuilder& mb, float w, float d, gfx::Mat m = gfx::Mat::Asphalt) {
    mb.mat(m);
    bool o = mb.worldUV(true);
    mb.box({0, -0.05f, 0}, {w, 0.1f, d}, WHITE);
    mb.worldUV(o);
}

bool showcase(MeshBuilder& mb, const std::string& what) {
    auto at = [&](float x, float z, float ry, const std::function<void()>& f) {
        mb.push(); mb.translate(x, 0, z); mb.rotateY(ry); f(); mb.pop();
    };
    if (what == "block" || what == "block9") {
        ground(mb, 60, 60, Mat::Grass);
        at(0, 0, 0, [&] { panelBlock(mb, 18, 16, 10, hex(0xd9cdb8), true, what == "block9" ? 1 : 2); });
    } else if (what == "shop") {
        ground(mb, 40, 30, Mat::Sidewalk);
        at(0, 0, 0, [&] { shopBuilding(mb, "БТА", hex(0x4a6a8a), hex(0x5a7a9a), 100); });
    } else if (what == "garage") {
        ground(mb, 30, 20, Mat::Dirt);
        for (int i = 0; i < 3; i++) at(-6 + i * 6.0f, 0, 0, [&] { garage(mb, hex(0x8a8a7a + i * 0x080808), hex(i == 1 ? 0x3a5a6a : 0x6a3a2a)); });
    } else if (what == "entrance") {
        ground(mb, 20, 20, Mat::Grass);
        at(0, 0, 0, [&] { shelterEntrance(mb, 5.5f, 2.8f, hex(0x7b6a5a)); });
    } else if (what == "cars" || what == "car") {
        ground(mb, 30, 20);
        const unsigned cols[4] = {0x7a2a2a, 0x2a4a7a, 0xcfcfcf, 0x4a5a3a};
        if (what == "car") at(0, 0, 0, [&] { carStyled(mb, hex(cols[0]), 0); });
        else
            for (int i = 0; i < 4; i++) at(-7.5f + i * 5.0f, 0, 0.6f, [&] { carStyled(mb, hex(cols[i]), i); });
    } else if (what == "props") {
        ground(mb, 30, 20, Mat::Sidewalk);
        at(-8, 0, 0, [&] { bench(mb); });
        at(-4, 0, 0, [&] { streetLamp(mb, -1); });
        at(0, 0, 0, [&] { busStop(mb); });
        at(4.5f, 0, 0, [&] { trashBin(mb); });
        at(8, 0, 0, [&] { fenceSegment(mb, 4, hex(0x3a5a3a)); });
        at(-2, 0, 4, [&] { hedge(mb, 5); });
        at(4, 0, 4, [&] { bush(mb, 1, 3); });
    } else if (what == "trees") {
        ground(mb, 30, 20, Mat::Grass);
        for (int i = 0; i < 3; i++) at(-6 + i * 6.0f, 0, 0, [&] { tree(mb, 1.1f, (unsigned)(i + 30)); });
        for (int i = 0; i < 6; i++) at(-7 + i * 2.5f, 0, 4, [&] { grassTuft(mb, 1.5f, i); });
        at(9, 0, 3, [&] { bush(mb, 1.0f, 7); });
    } else if (what == "playground") {
        ground(mb, 50, 30, Mat::Grass);
        at(0, 0, 0, [&] { playground(mb); });
    } else if (what == "sport") {
        ground(mb, 60, 50, Mat::Grass);
        at(0, 0, -12, [&] { sportsField(mb); });
        at(0, 0, 12, [&] { basketballCourt(mb); });
    } else if (what == "shelter") {
        ground(mb, 16, 12, Mat::Concrete);
        at(-4.5f, -1, 0, [&] { fvu(mb); });
        at(-0.5f, -1, 0, [&] { generator(mb); });
        at(2.5f, -1, 0, [&] { waterTank(mb); });
        at(5.5f, -1.5f, kPi / 2, [&] { hermeticDoor(mb); });
        at(-4, 2.5f, 0, [&] { crateBody(mb, 1); mb.push(); mb.translate(0, 0.37f, -0.4f); mb.rotateX(-1.9f); crateLid(mb, 1); mb.pop(); });
        at(-1.5f, 2.5f, 0.3f, [&] { militaryCrate(mb, 2); });
        at(0.5f, 2.5f, 0, [&] { barrel(mb, hex(0x2a4a6a)); });
        at(2.5f, 2.5f, kPi / 2, [&] { bunkBed(mb, hex(0x5a6a4a)); });
        at(-6.5f, 2.5f, 0, [&] { hatch(mb, true); });
    } else if (what == "shelter2") {
        ground(mb, 16, 12, Mat::Concrete);
        at(-5, -1, 0, [&] { radioStation(mb); });
        at(-2, -1, 0, [&] { workbenchShelter(mb); });
        at(1.5f, -1, 0, [&] { canShelf(mb, 5); });
        at(4, -1, 0, [&] { locker(mb); });
        at(5, -1, 0, [&] { locker(mb); });
        at(-5, 2.5f, 0, [&] { schoolDesk(mb); });
        at(-2.5f, 2.5f, 0, [&] { medBed(mb); });
        at(0, 2.5f, 0, [&] { toiletStall(mb); });
        at(1.5f, 2.5f, 0, [&] { ladder(mb, 4); });
        at(3, 2.5f, 0, [&] { noteOnBox(mb); });
        at(5, 2.5f, 0, [&] { mb.translate(0, 0.8f, 0); bar(mb); });
        at(0, -1.6f, 0, [&] { mb.translate(0, 3.0f, 0); pipeRun(mb, 12, 3, hex(0x7a6a5a)); });
        at(0, -1.6f, 0, [&] { mb.translate(0, 3.6f, 0.5f); cableTray(mb, 12); });
        at(3, 1, 0, [&] { mb.translate(0, 3.0f, 0); cageLamp(mb, true); });
        at(6, -1.6f, 0, [&] { mb.translate(0, 1.6f, 0); gasMaskOnHook(mb, 1); });
    } else if (what == "people") {
        ground(mb, 16, 10, Mat::Sidewalk);
        PersonStyle a; a.shirt = hex(0x3a5a8a); a.seed = 3;
        PersonStyle b; b.female = true; b.shirt = hex(0xb04a5a); b.pants = hex(0x2a2a3a); b.seed = 8;
        PersonStyle c; c.granny = true; c.shirt = hex(0x6a4a3a); c.seed = 5;
        PersonStyle d; d.cop = true; d.shirt = hex(0x3a4a6a); d.pants = hex(0x2a3448); d.seed = 1;
        PersonStyle e; e.digger = true; e.shirt = hex(0x4a5a3a); e.pants = hex(0x3a3a2a); e.seed = 2;
        PersonStyle f; f.sitting = true; f.shirt = hex(0x8a8a4a); f.seed = 11;
        const PersonStyle* ps[6] = {&a, &b, &c, &d, &e, &f};
        for (int i = 0; i < 6; i++) at(-3.75f + i * 1.5f, 0, 0, [&] { appendPerson(mb, *ps[i], i == 1 || i == 4 ? 1.0f : 0.0f); });
    } else if (what == "items" || what == "items2") {
        ground(mb, 4, 3, Mat::Wood);
        std::vector<std::string> names = what == "items"
            ? std::vector<std::string>{"Гаечный ключ", "Фонарик", "Лом", "Молоток", "Налобник", "ГП-5", "Фильтр", "Аптечка"}
            : std::vector<std::string>{"Батарейки", "Бинт", "Антирад", "Значок ГО", "Армейская фляга", "Фонарь «Жучок»", "Медаль «За отвагу»",
                                       "Кассета с эфиром", "Полевой телефон", "Карта тоннелей", "Дозиметр ДП-5", "Золотой значок ГО"};
        int n = (int)names.size(), cols = 4;
        for (int i = 0; i < n; i++) {
            mb.push(); mb.translate(-1.2f + (i % cols) * 0.8f, 0, -0.5f + (i / cols) * 0.7f);
            item(mb, names[i]);
            mb.pop();
        }
    } else if (what == "creatures") {
        ground(mb, 6, 4, Mat::Concrete);
        at(-1.2f, 0, 0, [&] { rat(mb, false); });
        at(0, 0, 0, [&] { rat(mb, true); });
        at(1.6f, 0, 0, [&] { radBarrel(mb); });
        at(0, -1.2f, 0, [&] { mb.translate(0, 0.7f, 0); noticeBoard(mb); });
    } else {
        return false;
    }
    return true;
}

}  // namespace models
