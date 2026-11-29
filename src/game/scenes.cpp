// Deterministic scene setups for --screenshot (used by all agents to check their work).
#include "game/game.h"
#include "game/ui/menu.h"
#include "game/ui/panel.h"
#include "game/ui/story_ui.h"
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
    } else {
        LOGW("unknown scene '%s', using city", scene.c_str());
        tpNow("out", -14, 6.5f, 0);
    }
    message.clear();
    messageT = 0;
}

}  // namespace game
