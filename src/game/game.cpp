// game/game.cpp — lifecycle, main update loop, common actions.
#include "game/game.h"
#include <algorithm>
#include "game/builders.h"
#include "game/items.h"
#include "game/ui/hud.h"
#include "game/ui/icons.h"
#include "game/ui/journal.h"
#include "game/ui/keypad.h"
#include "game/ui/menu.h"
#include "game/ui/panel.h"
#include "game/ui/story_ui.h"
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/audio.h"
#include "core/i18n.h"
#include "core/input.h"
#include "core/log.h"
#include "core/platform.h"
#include "core/sfx.h"
#include "gfx/material.h"
#include "gfx/renderer.h"
#include "gfx/weather.h"
#include "models/models.h"
#include "raymath.h"
#include "tex/texgen.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace game {

Game::Game() = default;
Game::~Game() = default;

bool Game::init(const core::AppOptions& o) {
    opts = o;
    loadSettings();
    if (!o.lang.empty()) language = o.lang;
    core::i18n::setLang(language == "uk" ? core::i18n::Lang::UK : language == "en" ? core::i18n::Lang::EN : core::i18n::Lang::RU);
    gfx::materialsInit();
    tex::buildLibrary(quality);
    gfx::setMacroTexture(tex::macroTexture());   // gfx: world-space anti-tiling
    if (!gfx::renderer().init()) return false;
    hud = std::make_unique<ui::Hud>();
    panel = std::make_unique<ui::PanelUI>();
    storyUI = std::make_unique<ui::StoryUI>();
    menu = std::make_unique<ui::MenuUI>();
    journal = std::make_unique<ui::JournalUI>();
    keypad = std::make_unique<ui::KeypadUI>();
    panel->onClose = [this]() { if (!dead) busy = descent.active || fade.active; };
    keypad->onClose = [this]() { if (!dead) busy = descent.active || fade.active; };

    if (!o.screenshot.empty()) {
        setupScene(o.scene, o.time);
        return true;
    }
    if (o.autotest) {
        newGame(o.seed ? o.seed : 12345);
        startPlaying();
        return true;
    }
    // menu background: the saved world (or a fresh one)
    if (!hasSave() || !continueGame()) newGame(o.seed);
    screen = Screen::Menu;
    core::audio::setInMenu(true);
    return true;
}

void Game::shutdown() {
    ui::unloadIcons();
    for (auto& p : people) if (p.model) p.model->unload();
    for (auto& w : walkers) if (w.model) w.model->unload();
    if (cop.model) cop.model->unload();
    if (digger.model) digger.model->unload();
    world.clear();
    models::clearCache();
    gfx::renderer().shutdown();
    gfx::materialsShutdown();
}

// ------------------------------------------------------------------ lifecycle
void Game::buildWorld(unsigned s) {
    double t0 = GetTime();
    for (auto& p : people) if (p.model) p.model->unload();
    for (auto& w : walkers) if (w.model) w.model->unload();
    people.clear();
    walkers.clear();
    killDigger();
    rats.clear();
    world.clear();
    seed = s;
    rng.seed(s);
    noGo = buildCity(*this);
    buildInteriors(*this);
    generateShelters(s);
    placeHazards();
    spawnCityPeople();
    setupCar();
    buildExtras();
    // re-place furniture saved in the apartment
    std::vector<Placed> keep = placed;
    placed.clear();
    for (auto& p : keep) placeFurniture(p.name, p.x, p.z, p.a, true, &p.fridge);
    // run-time randomness after the deterministic layout
    rng.seed(s ^ (unsigned)std::chrono::steady_clock::now().time_since_epoch().count());
    if (opts.fixedStep()) rng.seed(s * 7919u + 1);
    worldBuilt_ = true;
    LOGI("game: world built (seed %u) in %.2f s", s, GetTime() - t0);
    if (getenv("DIGGER_STATS")) {
        for (auto& [id, z] : world.zones()) {
            int tris = 0;
            for (auto& p : z.mesh.parts) tris += p.mesh.triangleCount;
            printf("STATS zone %-5s parts %2d triangles %d rects %zu\n", id.c_str(), (int)z.mesh.parts.size(), tris, z.rects.size());
        }
        printf("STATS build time %.2f s, materials %d\n", GetTime() - t0, gfx::materialCount());
    }
}

void Game::newGame(unsigned s) {
    if (!s) s = (unsigned)std::chrono::system_clock::now().time_since_epoch().count() | 1u;
    money = 100;
    inv = Inventory();
    hp = hunger = thirst = 100;
    hand.clear();
    worn.clear();
    flashOn = true;
    story = StoryState();
    placed.clear();
    kitchenFridge = {{"Хлеб", 0}, {"Консервы", 0}, {"Вода", 0}};
    granny = GrannyQuest();
    grannyQuestText.clear();
    sv = Survival();
    prog = Progress();
    contracts.clear();
    contractsDay = 0;
    collectorWants.clear();
    collectorDay = 0;
    fx = Feedback();
    tod = 0.25f;
    dead = false;
    busy = false;
    paused = false;
    seated = false;
    car = CarState();
    buildWorld(s);
    zone = "ap";
    player = Player();
    player.place(100, 300, 2.5f, 0);
    started = false;
}

bool Game::continueGame() { return load(); }

void Game::startPlaying() {
    screen = Screen::Playing;
    started = true;
    paused = false;
    menu->view = ui::MenuView::Pause;
    core::audio::setInMenu(false);
    if (!story.intro) storyStart();
    save();
}

void Game::returnToMenu() {
    paused = false;
    screen = Screen::Menu;
    menu->view = ui::MenuView::Main;
    panel->close();
    core::audio::setInMenu(true);
    core::audio::setRunning(false);
    core::input::setCursorLocked(false);
}

void Game::rebuildForLanguage() {
    core::i18n::setLang(language == "uk" ? core::i18n::Lang::UK : language == "en" ? core::i18n::Lang::EN : core::i18n::Lang::RU);
    saveSettings();
    // signs/labels are textures rendered with translated text: rebuild the world
    Player keepPlayer = player;
    std::string keepZone = zone;
    if (started) save();
    tex::clearSignCache();
    models::clearCache();
    ui::unloadIcons();
    if (started) {
        load();
        player = keepPlayer;
        zone = keepZone;
    } else {
        buildWorld(seed);
    }
}

// ------------------------------------------------------------------ common actions
void Game::msg(const std::string& text, float dur) {
    message = text;
    messageT = dur;
}

Zone& Game::curZone() {
    Zone* z = world.zone(zone);
    if (!z) z = world.zone("out");
    return *z;
}

Shelter* Game::curShelter() {
    Zone* z = world.zone(zone);
    if (!z || z->shelter < 0 || z->shelter >= (int)shelters.size()) return nullptr;
    return &shelters[z->shelter];
}

void Game::tpNow(const std::string& zn, float x, float z, float yaw) {
    Zone* q = world.zone(zn);
    if (!q) return;
    zone = zn;
    player.place(x, q->y, z, yaw);
    for (auto& c : people) {
        if (!c.clerk || c.zone != zn) continue;
        c.wave = 3.2f;
        msg("Продавец: «Ооо, добро пожаловать в магазин! Что желаете купить?»", 4.2f);
    }
}

void Game::tp(const std::string& zn, float x, float z, float yaw) {
    if (fade.active) return;
    busy = true;
    fade = Fade();
    fade.active = true;
    fade.dur = 0.7f;
    fade.mid = [this, zn, x, z, yaw]() { tpNow(zn, x, z, yaw); };
}

bool Game::full() {
    if (!inv.isFull()) return false;
    msg("Рюкзак полон: " + std::to_string(inv.used()) + "/" + std::to_string(inv.capacity()) + ". Побольше — у продавца в БТА");
    return true;
}

void Game::addItem(const std::string& n) {
    int c = 0;
    if (items::tracksCondition(n) && inShelter()) {
        float r = rand01();
        c = r < 0.4f ? 0 : r < 0.7f ? 1 : r < 0.9f ? 2 : 3;
    }
    inv.add(n, c);
    feedItem(n);
    if (items::isArtifact(n)) {
        stat("artifacts");
        if (items::rarity(n) == items::Legendary) stat("legendary");
    }
}

void Game::give(const std::string& n, bool equip) {
    addItem(n);
    if (equip || (hand.empty() && worn.empty() && !items::neverInHand(n))) setHand(n);
}

void Game::setHand(const std::string& n) { hand = n; }

void Game::wearItem(const std::string& n, float p) {
    int i = inv.indexOf(n);
    if (i < 0 || inv.items[i].cond > 2 || rand01() > p) return;
    inv.items[i].cond++;
    msg(n + ": состояние — " + items::conditionLabel(n, inv.items[i].cond), 3.5f);
}

void Game::penalty() {
    inv.clear();
    sv.bleeding = false;
    sv.rad = 0;
    sv.filter = 0;
    money >>= 1;
    hp = hunger = thirst = 100;
    worn.clear();
    hand.clear();
    save();
}

void Game::gameOver(const std::string& reason) {
    if (dead) return;
    if (car.driving) exitCar();
    penalty();
    dead = true;
    busy = true;
    deathReason = reason;
    panel->close();
    journal->close(*this);
    keypad->close();
    busy = true;
    menu->view = ui::MenuView::GameOver;
    killDigger();
    clearRats();
    LOGI("game: game over: %s", reason.c_str());
}

void Game::revive() {
    dead = false;
    descent.active = false;
    fade.active = false;
    weld = Weld();
    killDigger();
    clearRats();
    fx.hurt = fx.shake = 0;
    for (auto& [id, z] : world.zones()) z.lit = false;
    tpNow("hosp", -170, -1.2f, 0);
    player.pitch = 0.3f;
    busy = false;
    menu->view = ui::MenuView::Pause;
    msg("Ты очнулся в больнице. Вещи потеряны, деньги поделены пополам.", 6);
    save();
}

void Game::openJournal(int tab) {
    if (busy || paused || dead) return;
    busy = true;
    journal->open(tab);
    core::sfx::play(core::sfx::Id::Click, 0.5f);
}

void Game::use() {
    if (seated) { seated = false; player.pos = seatReturn; busy = false; return; }
    if (car.driving) { exitCar(); return; }
    if (busy || paused || dead) return;
    Interactable* a = world.raycast(zone, player.viewRay(), 4.5f);
    if (a && a->fn) {
        auto fn = a->fn;   // copy: the callback may add/remove interactables
        fn();
        return;
    }
    if (hand == "Молоток") hammerAction();
}

// ------------------------------------------------------------------ frame
PlayerInput Game::gatherInput(float dt) {
    PlayerInput in;
    float f = (IsKeyDown(KEY_W) ? 1.f : 0.f) - (IsKeyDown(KEY_S) ? 1.f : 0.f);
    float s = (IsKeyDown(KEY_D) ? 1.f : 0.f) - (IsKeyDown(KEY_A) ? 1.f : 0.f);
    in.look.x = ((IsKeyDown(KEY_LEFT) ? 1.f : 0.f) - (IsKeyDown(KEY_RIGHT) ? 1.f : 0.f)) * dt * 2;
    in.look.y = ((IsKeyDown(KEY_UP) ? 1.f : 0.f) - (IsKeyDown(KEY_DOWN) ? 1.f : 0.f)) * dt * 1.5f;
    Vector2 md = core::input::mouseDelta();
    in.look.x -= md.x * 0.0025f;
    in.look.y -= md.y * 0.0025f;
    const auto& ts = core::input::touchControls();
    in.move = {s + ts.move.x, f + ts.move.y};
    in.look.x -= ts.look.x * 0.006f;
    in.look.y -= ts.look.y * 0.005f;
    in.run = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) || hud->runLatched;
    in.jump = IsKeyPressed(KEY_SPACE);
    if (ts.tap) use();
    return in;
}

void Game::frame(float dt) {
    frameDt = dt;
    gameTime += dt;
    gfx::renderer().setQuality(quality);
    if (screen == Screen::Menu) {
        tod = std::fmod(tod + dt / 480.0f, 1.0f);
        core::input::setCursorLocked(false);
        drawWorld();
        gfx::renderer().present();
        menu->draw(*this);
        return;
    }
    bool overlay = panel->isOpen() || storyUI->isOpen() || journal->isOpen() || keypad->isOpen() || paused || dead;
    bool wasPaused = paused;
    if (!overlay) hud->claim(*this);
    update(dt);
    drawWorld();
    gfx::renderer().present();
    overlay = panel->isOpen() || storyUI->isOpen() || journal->isOpen() || keypad->isOpen() || paused || dead;
    if (!overlay || panel->isOpen()) {
        ui::HudActions a = hud->draw(*this);
        if (!panel->isOpen()) {
            if (a.action) use();
            if (a.crouch && !busy) player.toggleCrouch();
            if (a.jump && !busy) player.jump();
            if (a.inventory) openBackpack();
            if (a.journal) openJournal(0);
            if (a.light && !busy) toggleLight();
            if (a.mask && !busy) toggleMask();
            if (a.heal && !busy) quickHeal();
            if (a.pause && !dead) { paused = true; menu->view = ui::MenuView::Pause; }
        }
    }
    if (panel->isOpen()) panel->draw();
    else if (keypad->isOpen()) keypad->draw();
    else if (journal->isOpen()) journal->draw(*this);
    else if (storyUI->isOpen()) storyUI->draw();
    else if (dead) menu->draw(*this);
    else if (paused) {
        if (wasPaused && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) && menu->view == ui::MenuView::Pause) paused = false;
        else menu->draw(*this);
    }
    // fade / descent overlay
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    if (fade.active) {
        float k = fade.t / fade.dur;
        float a = k < 0.5f ? k * 2 : (1 - k) * 2;
        DrawRectangle(0, 0, (int)W, (int)H, Color{0, 0, 0, (unsigned char)(255 * std::clamp(a, 0.0f, 1.0f))});
    }
    if (descent.active) {
        DrawRectangle(0, 0, (int)W, (int)H, Color{0, 0, 0, 200});
        core::drawTextCentered(descent.dir > 0 ? "Спускаемся по длинной лестнице…" : "Поднимаемся по лестнице…", {0, H * 0.45f, W, 50 * ui::S()}, 30 * ui::S(),
                               WHITE, true);
    }
    bool lock = !core::touchUI() && !overlay && !opts.fixedStep() && IsWindowFocused();
    core::input::setCursorLocked(lock);
}

void Game::update(float dt) {
    if (IsKeyPressed(KEY_BACK) && !panel->isOpen() && !storyUI->isOpen() && !journal->isOpen() && !keypad->isOpen() && !dead) { paused = !paused; menu->view = ui::MenuView::Pause; }
    bool overlay = panel->isOpen() || storyUI->isOpen() || journal->isOpen() || keypad->isOpen();
    if (paused || dead) { core::audio::setRunning(false); return; }
    if (messageT > 0) messageT -= dt;
    float prevTod = tod;
    tod = std::fmod(tod + dt / 480.0f, 1.0f);
    if (tod < prevTod) {   // a new day: fresh contracts, a new collector order
        prog.day++;
        if (started && zone != "ap") msg("Новый день: " + std::to_string(prog.day) + ". На доске объявлений — новые заказы", 4);
    }
    // weather: occasional rain showers
    rainTimer -= dt;
    if (rainTimer <= 0) { rainTimer = 60 + rand01() * 120; rain = rand01() < 0.35f ? 0.5f + rand01() * 0.5f : 0; }
    if (fade.active) {
        fade.t += dt;
        if (!fade.midDone && fade.t >= fade.dur / 2) { fade.midDone = true; if (fade.mid) fade.mid(); }
        if (fade.t >= fade.dur) { fade.active = false; if (!descent.active && !overlay && !dead) busy = false; }
    }
    if (descent.active) {
        descent.t += dt;
        float k = std::min(descent.t / 2.5f, 1.0f);
        player.pos.y = descent.a + (descent.b - descent.a) * k;
        if (k >= 1) arrive(descent.dir);
    }
    PlayerInput in;
    if (!overlay && !busy) in = gatherInput(dt);
    if (opts.autotest) autotestFrame(dt, in);
    if (!overlay && !busy && !dead) {
        if (IsKeyPressed(KEY_E)) use();
        if (IsKeyPressed(KEY_C)) player.toggleCrouch();
        if (IsKeyPressed(KEY_I) || IsKeyPressed(KEY_TAB)) openBackpack();
        if (IsKeyPressed(KEY_F)) toggleLight();
        if (IsKeyPressed(KEY_G)) toggleMask();
        if (IsKeyPressed(KEY_H)) quickHeal();
        if (IsKeyPressed(KEY_J)) openJournal(0);
        if (IsKeyPressed(KEY_M)) openJournal(1);
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) { paused = true; menu->view = ui::MenuView::Pause; }
    } else if (car.driving && (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ESCAPE))) {
        exitCar();
    } else if (seated && IsKeyPressed(KEY_E)) use();
    if (car.driving) {
        PlayerInput cin = in;
        if (overlay) cin = PlayerInput();
        updateCar(dt, cin);
    } else if (!descent.active) {
        player.update(dt, in, world, zone, busy || overlay || seated);
    }
    // what are we looking at
    hint.clear();
    if (!busy && !overlay && !car.driving) {
        if (Interactable* a = world.raycast(zone, player.viewRay(), 4.5f)) hint = a->hint;
    }
    updateStats(dt);
    updateHazards(dt);
    updateSurvival(dt);
    updateNpcs(dt);
    updateCreatures(dt);
    updateProgress(dt);
    // camera shake (damage, hits)
    if (fx.shake > 0) {
        float a = fx.shake * 0.12f;
        player.shake = {(rand01() - 0.5f) * a, (rand01() - 0.5f) * a, (rand01() - 0.5f) * a};
    } else player.shake = {};
    // prop animations (falling bars, crate lids)
    for (auto& p : world.props()) {
        if (p.fallT >= 0 && p.visible) {
            p.fallT += dt;
            Vector3 q = {p.pos.x, p.pos.y - p.fallT * 4.0f * p.fallT, p.pos.z};
            p.xf = MatrixMultiply(MatrixRotateZ(p.fallT * 5), MatrixTranslate(q.x, q.y, q.z));
            if (p.fallT > 1) p.visible = false;
        }
        if (p.isLid && std::fabs(p.lidTarget - p.lidAngle) > 0.001f) {
            p.lidAngle += (p.lidTarget - p.lidAngle) * std::min(1.0f, dt * 8);
            p.xf = MatrixMultiply(MatrixRotateX(p.lidAngle), MatrixTranslate(p.pos.x, p.pos.y, p.pos.z));
        }
    }
    core::audio::setRunning(player.running && !busy);
    gfx::setDust(inShelter());
    // autosave
    static float autosave = 0;
    autosave += dt;
    if (autosave > 30 && !busy) { autosave = 0; save(); }
}

void Game::updateStats(float dt) {
    if (dead || (busy && !descent.active)) return;
    float rm = (player.running ? 2.2f : 1.0f) * (hasPerk("endurance") ? 0.75f : 1.0f);
    hunger = std::max(0.0f, hunger - dt * rm * 100 / 2100);
    thirst = std::max(0.0f, thirst - dt * rm * 100 / 2100);
    if (hunger <= 0 || thirst <= 0) {
        hp -= dt * 2;
        if (hp <= 0) gameOver(hunger > 0 ? "Ты умер от жажды." : "Ты умер от голода.");
        static float warn = 0;
        if ((warn -= dt) <= 0) { warn = 20; msg(hunger <= 0 ? "Ты голоден: здоровье тает. Поешь!" : "Жажда: здоровье тает. Попей воды!"); }
    }
}

void Game::updateHazards(float dt) {
    if (dead) return;
    if (inShelter() && weld.timer > 0 && !busy) {
        weld.timer -= dt;
        if (weld.timer <= 0) {
            weld.active = true;
            weld.t = 30;
            weld.hits = 0;
            msg("Чопы заварили люк! Выбивай дверь, пока шов не остыл!");
        }
    }
    if (weld.active) {
        weld.t -= dt;
        if (weld.t <= 0) { weld.active = false; gameOver("Заварка остыла. Люк закрыт навсегда, а ты остался под землёй."); }
    }
    if (glowTimer > 0) glowTimer -= dt;
    // flashlight wears out
    bool lightUsed = lightWorks() && curZone().kind == ZoneKind::Dark;
    if (lightUsed && (flashWear += dt) > 150) {
        flashWear = 0;
        wearItem(hand == "Фонарик" ? "Фонарик" : "Налобник", 0.3f);
    }
}

}  // namespace game
