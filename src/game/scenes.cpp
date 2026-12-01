// Deterministic scene setups for --screenshot (used by all agents to check their work).
#include "game/game.h"
#include "game/ui/menu.h"
#include "game/ui/panel.h"
#include "game/ui/story_ui.h"
#include "game/ui/journal.h"
#include "game/ui/keypad.h"
#include "core/audio.h"
#include "core/log.h"
#include <cmath>

namespace game {

void Game::setupScene(const std::string& scene, const std::string& time) {
    unsigned s = opts.seed ? opts.seed : 7;
    newGame(s);
    tod = time == "night" ? 0.75f : time == "dusk" ? 0.02f : time == "morning" ? 0.1f : 0.25f;
    if (scene == "menu") {
        screen = Screen::Menu;
        menu->view = ui::MenuView::Main;
        core::audio::setInMenu(true);
        return;
    }
    screen = Screen::Playing;
    started = true;
    story.intro = true;
    menu->view = ui::MenuView::Pause;
    rain = 0;
    rainTimer = 1e9f;
    cop.t = 1e9f;
    core::audio::setInMenu(false);
    if (scene == "city") {
        tpNow("out", -14, 6.5f, 0);
        player.lookAt({8, 3.5f, 14});
    } else if (scene == "street") {
        tpNow("out", -25, -16, 0);
        player.lookAt({-20, 6, -32});
    } else if (scene == "shelter") {
        Shelter& S = shelters[0];
        give("Фонарик", true);
        flashOn = true;
        zone = S.zone;
        player.place(S.x - 2, -50, S.z + 3, -PI / 2);
        player.lookAt({S.x + 12, -49, S.z + 3});
        weld.timer = -1;
    } else if (scene == "shelter_lit") {
        Shelter& S = shelters[0];
        zone = S.zone;
        world.zone(S.zone)->lit = true;
        player.place(S.x - 2, -50, S.z + 3, -PI / 2);
        player.lookAt({S.x + 12, -49.5f, S.z + 3});
    } else if (scene == "hatch") {
        Shelter& S = shelters[0];
        tpNow("out", S.x + 3, S.z + 9, 0);
        player.lookAt({S.x, 1, S.z + 4});
    } else if (scene == "apartment") {
        tpNow("ap", 100, 2.5f, 0);
        player.pitch = -0.05f;
    } else if (scene == "kitchen") {
        tpNow("ap", 90, 2, 0.6f);
    } else if (scene == "stairwell") {
        tpNow("sw", 150, -9.8f, PI);
    } else if (scene == "shop") {
        tpNow("bta", 0, 3.5f, 0);
        message.clear();
    } else if (scene == "food") {
        tpNow("chet", -60, 5, 0);
        message.clear();
    } else if (scene == "inventory") {
        tpNow("ap", 100, 2.5f, 0);
        for (const char* n : {"Гаечный ключ", "Фонарик", "ГП-5", "ГП-7", "ПДФ-6", "Фильтр", "Хлеб", "Вода", "Аптечка", "Металл", "Резина", "Стекло"}) inv.add(n);
        hand = "Фонарик";
        openBackpack();
    } else if (scene == "craft") {
        tpNow("ap", 100, 2.5f, 0);
        for (const char* n : {"Металл", "Активированный уголь", "Ткань", "Стекло", "Химреагент"}) inv.add(n);
        openWorkbench();
    } else if (scene == "story") {
        tpNow("ap", 100, 2.5f, 0);
        story.intro = false;
        storyStart();
    } else if (scene == "car") {   // gfx: headlights (use --time night)
        tpNow("out", car.pos.x - 6, car.pos.z + 3, 0);
        enterCar();
        car.camYaw += PI * 0.8f;   // look back at the front of the car
    } else if (scene == "gas" || scene == "gas_door" || scene == "rats" || scene == "radiation") {
        // most dangerous shelter: a gas room / rats in the beam / a leaking barrel
        Shelter& S = shelters[story.vault >= 0 ? story.vault : 0];
        give("Фонарик", true);
        flashOn = true;
        zone = S.zone;
        weld.timer = -1;
        sv.battery = 64;
        inv.add("Счётчик радиации");
        prog.level = 3; prog.xp = 70;
        const Hazard* want = nullptr;
        for (auto& h : S.hazards)
            if (((scene == "gas" || scene == "gas_door") && h.kind == HazardKind::Gas) || (scene == "radiation" && h.kind == HazardKind::Radiation)) { want = &h; break; }
        if (scene == "gas_door" && want) {   // gfx: the gas volume seen from outside the room
            float cx = (want->x0 + want->x1) / 2, cz = (want->z0 + want->z1) / 2;
            float dz = std::fabs(want->z0 - S.z) < std::fabs(want->z1 - S.z) ? -1.0f : 1.0f;   // corridor side
            float pz = dz < 0 ? want->z0 - 1.6f : want->z1 + 1.6f;
            player.place(cx, -50, pz, 0);
            player.lookAt({cx, -49.0f, cz});
        } else if (scene == "gas" && want) {
            inv.add("ГП-7"); inv.add("Фильтр"); inv.add("Фильтр");
            toggleMask();
            sv.filter = 72;
            float cx = (want->x0 + want->x1) / 2, cz = (want->z0 + want->z1) / 2;
            player.place(cx, -50, cz, 0);
            player.lookAt({cx + 3, -49.2f, want->z0});
            sv.inGas = true;
        } else if (scene == "radiation" && want) {
            player.place(want->x + 2.5f, -50, want->z + 0.5f, 0);
            player.lookAt({want->x, -49.4f, want->z});
            sv.rad = 34;
        } else {
            player.place(S.x - 2, -50, S.z + 3, -PI / 2);
            player.lookAt({S.x + 8, -49.6f, S.z + 3});
            spawnRats(S);
            hand = "Лом";
            inv.add("Лом");
            inv.add("Налобник");
            for (size_t i = 0; i < rats.size() && i < 3; i++) {
                rats[i].pos = {S.x + 3.0f + i * 1.3f, -50, S.z + 2.4f + (i % 2) * 1.2f};
                rats[i].yaw = -PI / 2;
                rats[i].state = RatState::Chase;
            }
            sv.noise = 0.45f;
            hp = 62;
            sv.bleeding = true;
            fx.hurt = 0.5f;
            inv.add("Бинт");
        }
    } else if (scene == "journal" || scene == "map" || scene == "skills" || scene == "achievements" || scene == "shelter_map") {
        tpNow("out", -14, 6.5f, 0);
        prog.level = 4; prog.xp = 120; prog.perkPoints = 1;
        prog.perks = {"silent", "lungs"};
        prog.upFlash = 1;
        prog.stats = {{"shelters", 2}, {"trips", 3}, {"masks", 7}, {"rats", 6}, {"searched", 14}, {"crates", 3}, {"artSold", 2}, {"contracts", 1}, {"earned", 640}};
        prog.achievements = {"descent", "light", "crowbar", "masks"};
        story.notes = 3;
        for (int i = 0; i < 3 && i < (int)shelters.size(); i++) shelters[i].discovered = true;
        shelters[0].visited = true;
        refreshContracts();
        contracts[0].accepted = true;
        if (contracts.size() > 2) contracts[2].accepted = true;
        collectorWants = "Кассета с эфиром";
        granny = {true, {"Хлеб", "Молоко"}, 110};
        grannyQuestText = "Квест: Хлеб, Молоко → 110 грн";
        if (scene == "shelter_map") {
            Shelter& S = shelters[story.vault];
            zone = S.zone;
            for (auto& h : S.hazards) h.seen = true;
            player.place(S.x + 6, -50, S.z + 3, -PI / 2);
        }
        busy = true;
        journal->open(scene == "journal" ? 0 : scene == "skills" ? 2 : scene == "achievements" ? 3 : 1);
    } else if (scene == "board") {
        tpNow("sw", 150, -9.6f, -PI / 2);
        player.lookAt({152.6f, 301.9f, -9.6f});
        openBoard();
    } else if (scene == "board_view") {
        tpNow("sw", 148.4f, -8.2f, 0);
        player.lookAt({152.6f, 301.7f, -9.6f});
    } else if (scene == "collector") {
        tpNow("lam", 42, 1.8f, -PI / 2);
        player.lookAt({45.6f, 301.4f, 1.8f});
        for (const char* n : {"Значок ГО", "Кассета с эфиром", "Карта тоннелей", "Армейская фляга", "Золотой значок ГО"}) inv.add(n);
        message.clear();
        openCollector();
    } else if (scene == "collector_view") {
        tpNow("lam", 40.5f, 2.5f, -PI / 2);
        player.lookAt({45.2f, 301.2f, 1.6f});
    } else if (scene == "keypad") {
        Shelter& S = shelters[story.vault];
        zone = S.zone;
        story.notes = 5;
        player.place(world.zone(S.zone)->bounds.x1 - 2.2f, -50, S.z + 3, -PI / 2);
        busy = true;
        keypad->hint = "Код из записок деда: " + vaultCode();
        keypad->open("«Объект-17»", [](const std::string&) { return false; });
    } else if (scene == "vault") {
        zone = "obj";
        player.place(416.5f, -50, 421.5f, 0);
        player.lookAt({420, -49.0f, 416.3f});
    } else if (scene == "garages") {   // decals: graffiti on the backs of the garages / a block end wall
        tpNow("out", 70, -60.5f, PI);
        player.lookAt({72, 1.3f, -54});
    } else if (scene == "blockend") {
        tpNow("out", -60.5f, -29.5f, 0);
        player.lookAt({-54, 0.9f, -31.7f});
    } else if (scene == "levelup") {
        Shelter& S = shelters[0];
        give("Фонарик", true);
        zone = S.zone;
        weld.timer = -1;
        world.zone(S.zone)->lit = true;
        player.place(S.x - 2, -50, S.z + 3, -PI / 2);
        player.lookAt({S.x + 12, -49.5f, S.z + 3});
        prog.level = 1;
        addXp(200, "test");
        feedItem("Медаль «За отвагу»");
        feedItem("Батарейки");
        feedItem("", "Отмечено на карте: убежище №3");
        fx.tip = "Новый уровень! Открой «Журнал» (J) → «Навыки» и выбери перк. Здоровье восстановлено.";
        fx.tipT = 8;
    } else {
        LOGW("unknown scene '%s', using city", scene.c_str());
        tpNow("out", -14, 6.5f, 0);
    }
    message.clear();
    messageT = 0;
}

}  // namespace game
