// game/game.h — the game: owns world + all gameplay state, implements the app delegate.
//
// Gameplay code is split by topic into several .cpp files that all implement parts of this
// class (see game/README.md). State is public on purpose: subsystems (shops, story, NPCs,
// UI) work on the same data, like the original game's globals.
#pragma once
#include "core/app.h"
#include "game/inventory.h"
#include "game/player.h"
#include "game/world.h"
#include "gfx/lighting.h"
#include "models/models.h"
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace game {

namespace ui {
class Hud;
class PanelUI;
class StoryUI;
class MenuUI;
}  // namespace ui

// ---------------------------------------------------------------- sub-state structs
struct Shelter {
    int index = 0;
    std::string zone;            // "s0".."s4"
    float x = 0, z = 0;          // surface hatch reference point (original S.x, S.z)
    int bars = 7;
    std::vector<int> barProps, barActs;
    bool fvuTried = false;
    int generator = 0;           // 0 = untouched, 1 = running, 2 = broken
    std::vector<int> noteIds;    // props/acts of the grandfather note (when spawned)
    int noteProp = -1, noteAct = -1;
    Vector3 notePos{};
};

struct Placed {                  // furniture placed in the apartment
    std::string name;
    float x = 0, z = 0, a = 0;
    std::vector<InvItem> fridge;
    int prop = -1, act = -1, rect = 0;
};

struct StoryState {
    bool intro = false;
    int notes = 0;               // 0..3 collected
    std::string at;              // shelter zone where the current note lies
    std::vector<std::string> used;
    bool done = false;
};

struct Walker {                  // pedestrians on the sidewalks
    std::shared_ptr<models::PersonModel> model;
    float x = 0, z = 0, a = -155, b = 155;
    int dir = 1;
    float speed = 1;
    float phase = 0;
    std::string zone = "out";
};

struct StaticPerson {            // clerks, grannies, nurse
    std::shared_ptr<models::PersonModel> model;
    std::string zone;
    Vector3 pos{};
    float ry0 = 0, ry = 0;
    float wave = 0;
    bool clerk = false;
};

struct GrannyQuest {
    bool active = false;
    std::vector<std::string> wants;
    int reward = 0;
};

struct Cop {
    std::shared_ptr<models::PersonModel> model;
    bool on = false;
    float x = 0, z = 6.5f, t = 20;
    int dir = 1;
};

struct DiggerNpc {
    bool present = false;
    bool hostile = false;
    bool gave = false;
    std::string zone;
    Vector3 pos{};
    float cooldown = 0;
    int act = -1;
    std::shared_ptr<models::PersonModel> model;
};

struct CarState {
    Vector3 pos{-22, 0, -11.5f};
    float ry = 0, v = 0, steer = 0;
    bool driving = false;
    int rect = 0, act = -1;
    const gfx::MeshSet* body = nullptr;
    const gfx::MeshSet* wheel = nullptr;
    float wheelRot = 0;
    float camYaw = 0;
};

struct Fade {
    bool active = false;
    float t = 0, dur = 0.7f;
    std::string text;
    std::function<void()> mid;
    bool midDone = false;
};

struct Descent {
    bool active = false;
    float t = 0, a = 0, b = 0;
    int dir = 1;
    int shelter = -1;
};

struct Weld {                    // "Чопы заварили люк": hit the exit 12 times in 30 s
    bool active = false;
    float t = 30;
    int hits = 0;
    float timer = -1;            // countdown until welding starts (-1 = never)
};

enum class Screen { Menu, Playing };

// ---------------------------------------------------------------- the game
class Game : public core::AppDelegate {
public:
    Game();
    ~Game() override;

    // core::AppDelegate
    bool init(const core::AppOptions& o) override;
    void frame(float dt) override;
    bool wantsQuit() override { return quit_; }
    int exitCode() override { return exitCode_; }
    void shutdown() override;

    // ---- lifecycle
    void buildWorld(unsigned seed);         // (re)creates all zones from the seed
    void newGame(unsigned seed);
    bool continueGame();                    // loads the save (rebuilds world with its seed)
    void startPlaying();                    // menu -> game
    void returnToMenu();
    void rebuildForLanguage();              // signs are textures: rebuild world, keep state

    // ---- common actions (game.cpp / actions.cpp)
    void msg(const std::string& text, float dur = 3.2f);
    void tp(const std::string& zone, float x, float z, float yaw);       // fade teleport
    void tpNow(const std::string& zone, float x, float z, float yaw);
    void use();                                 // "Действие": interact with what we look at
    bool full();                                // shows "backpack full" message
    void addItem(const std::string& n);         // into backpack (random condition in shelters)
    void give(const std::string& n, bool equip = false);
    void setHand(const std::string& n);
    void wearItem(const std::string& n, float p);   // condition degrades with probability p
    int cond(const std::string& n) const { return inv.cond(n); }
    void gameOver(const std::string& reason);
    void revive();
    void penalty();
    Zone& curZone();
    bool inShelter() const { return zone.size() > 1 && zone[0] == 's' && zone != "sw"; }
    Shelter* curShelter();
    float rand01() { return std::uniform_real_distribution<float>(0, 1)(rng); }
    int randInt(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }
    template <class T> const T& pick(const std::vector<T>& v) { return v[randInt(0, (int)v.size() - 1)]; }

    // ---- inventory use (inventory_use.cpp)
    void openBackpack();
    void useItem(int index);
    // ---- shops (shops.cpp)
    void buy(const std::string& n, int price);
    void buyFurniture(const std::string& n);
    void sellMask(int index);
    void openBtaShop();
    void openSellPanel();
    void openFurnitureCatalog();
    void openFridge(std::vector<InvItem>* store, const std::string& title);
    // ---- furniture (furniture.cpp)
    void hammerAction();
    bool placeFurniture(const std::string& n, float x, float z, float a, bool quiet, const std::vector<InvItem>* fridge = nullptr);
    void removeFurniture(int placedIndex);
    // ---- crafting (crafting.cpp)
    void openWorkbench();
    bool canCraft(int recipe) const;
    bool craft(int recipe);
    // ---- shelters (shelter.cpp)
    void generateShelters(unsigned seed);
    void descend(int shelter, int dir);
    void arrive(int dir);
    void shelterLoot(const std::string& hint);
    // ---- story (story.cpp)
    void storyStart();
    void storyEnterShelter(Shelter& s);
    void storyTakeNote(Shelter& s);
    std::string storyObjective() const;
    // ---- npcs (npc.cpp)
    void spawnCityPeople();
    void updateNpcs(float dt);
    void grannyTalk();
    void spawnDigger(Shelter& s);
    void killDigger();
    // ---- car (car.cpp)
    void setupCar();
    void enterCar();
    void exitCar();
    void updateCar(float dt, const PlayerInput& in);
    // ---- save (savegame.cpp)
    bool save();
    bool load();
    bool hasSave() const;
    void saveSettings();
    void loadSettings();
    // ---- day/night (daynight.cpp)
    gfx::LightEnv buildLightEnv() const;
    bool isNight() const;
    // ---- drawing (render.cpp)
    void drawWorld();
    void drawHand();
    void drawPerson(const models::PersonModel& pm, Vector3 pos, float ry, float walkPhase, float armWave);

    // ---- screenshot / autotest (scenes.cpp, autotest.cpp)
    void setupScene(const std::string& scene, const std::string& time);
    void autotestFrame(float dt, PlayerInput& in);

    // ================================================================ state
    World world;
    Player player;
    Inventory inv;
    std::string zone = "ap";
    int money = 100;
    float hp = 100, hunger = 100, thirst = 100;
    std::string hand;                 // item in hand ("" = empty)
    std::string worn;                 // gas mask worn
    bool flashOn = true;              // flashlight / headlamp switch
    float flashWear = 0;
    float tod = 0.25f;                // time of day 0..1 (0.25 = noon-ish; 480 s full cycle)
    float rain = 0;                   // 0..1
    float rainTimer = 60;
    float gameTime = 0;
    unsigned seed = 1;
    std::mt19937 rng;
    bool started = false;
    bool dead = false;
    bool busy = false;                // movement blocked (transitions, panels)
    bool paused = false;
    std::string deathReason;
    std::string grannyQuestText;

    std::vector<Shelter> shelters;
    std::vector<Rect2> noGo;          // city areas shelters must avoid
    std::vector<Placed> placed;
    std::vector<InvItem> kitchenFridge;
    StoryState story;
    std::vector<Walker> walkers;
    std::vector<StaticPerson> people;
    GrannyQuest granny;
    Cop cop;
    DiggerNpc digger;
    CarState car;
    Fade fade;
    Descent descent;
    Weld weld;
    float glowTimer = 0;              // chem light remaining
    bool seated = false;
    Vector3 seatReturn{};

    // UI
    Screen screen = Screen::Menu;
    std::unique_ptr<ui::Hud> hud;
    std::unique_ptr<ui::PanelUI> panel;
    std::unique_ptr<ui::StoryUI> storyUI;
    std::unique_ptr<ui::MenuUI> menu;
    std::string message;
    float messageT = 0;
    std::string hint;                 // what the crosshair points at
    bool hideHud = false;
    int quality = 1;
    std::string language = "ru";

    core::AppOptions opts;
    float frameDt = 0;

private:
    void update(float dt);
    void updateStats(float dt);
    void updateHazards(float dt);
    PlayerInput gatherInput(float dt);
    bool quit_ = false;
    int exitCode_ = 0;
    bool worldBuilt_ = false;
};

}  // namespace game
