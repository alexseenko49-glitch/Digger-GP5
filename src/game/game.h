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
#include <map>
#include <memory>
#include <set>
#include <random>
#include <string>
#include <vector>

namespace game {

namespace ui {
class Hud;
class PanelUI;
class StoryUI;
class MenuUI;
class JournalUI;
class KeypadUI;
}  // namespace ui

// ---------------------------------------------------------------- sub-state structs
// Shelter danger: hazards placed per shelter (see survival.cpp)
enum class HazardKind { Gas = 0, Radiation = 1, Water = 2 };
struct Hazard {
    HazardKind kind = HazardKind::Gas;
    float x0 = 0, x1 = 0, z0 = 0, z1 = 0;   // area (gas / water rooms)
    float x = 0, z = 0, r = 0;              // centre + radius (radiation hotspots)
    float strength = 1;
    int prop = -1;
    bool seen = false;           // shown on the shelter plan once the player came close
};
struct ShelterRoom {
    float x0, x1, z0, z1;
    std::string type;
    char side;
};

struct Shelter {
    int index = 0;
    int tier = 0;                // danger 0..4 (more gas, radiation, rats; better loot)
    std::vector<ShelterRoom> rooms;
    std::vector<Hazard> hazards;
    bool visited = false;        // descended at least once
    bool discovered = false;     // shown on the map (seen nearby, compass, notes)
    int searched = 0;            // loot spots searched (for map stats)
    int vaultAct = -1;           // hermetic door to the final bunker (story)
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
    int notes = 0;               // 0..5 collected
    std::string at;              // shelter zone where the current note lies
    std::vector<std::string> used;
    bool done = false;           // epilogue seen (final bunker reached)
    int vault = -1;              // shelter index holding the hermetic door to «Объект-17»
    bool vaultOpen = false;
};

// Rats in shelters: simple, readable AI (see creatures.cpp)
enum class RatState { Idle, Alert, Chase, Flee, Dead };
struct Rat {
    Vector3 pos{}, home{}, target{};
    float yaw = 0;
    int hp = 2;
    RatState state = RatState::Idle;
    float t = 0, cooldown = 0, squeak = 0, anim = 0, deadT = 0;
    int act = -1;
    bool big = false;            // a «крысиный король»: tougher, more damage
};

// Survival stats added on top of hp/hunger/thirst
struct Survival {
    float battery = 100;         // flashlight / headlamp battery %
    float filter = 0;            // life of the filter inside the worn mask (0 = none inserted)
    float rad = 0;               // accumulated dose 0..100
    bool bleeding = false;
    float noise = 0;             // 0..1 this frame (stealth)
    bool inGas = false, inWater = false;
    float radRate = 0;           // dose per second right now (dosimeter readout)
    float gasTime = 0;           // seconds spent protected in gas (achievement)
    float coughT = 0, geigerT = 0, stepT = 0, dripT = 5, breathT = 0, heartT = 0;
};

// Level / perks / upgrades / achievements / statistics (progression.cpp)
struct Progress {
    int xp = 0, level = 1, perkPoints = 0;
    std::set<std::string> perks;
    int upFlash = 0, upBag = 0, upMask = 0;      // workbench upgrades
    std::set<std::string> achievements;
    std::map<std::string, int> stats;           // counters: rats, masks, sold, contracts...
    unsigned tutorial = 0;                       // bitmask of shown tutorial tips
    int day = 1;
};

enum class ContractKind { Masks = 0, Supply, Rats, Explore, Artifact };
struct Contract {
    ContractKind kind = ContractKind::Masks;
    std::string item;            // item / mask name (Masks, Supply)
    int need = 1, have = 0;      // counters for Rats/Explore
    int shelter = -1;            // Explore target
    int reward = 0, xp = 0;
    bool accepted = false, done = false;
};

// short-lived feedback for the HUD (pickups, xp, banners, shake, damage flash)
struct FeedEntry { std::string text, item; Color color; float t; };
struct Feedback {
    std::vector<FeedEntry> feed;
    std::string banner, bannerSub;
    float bannerT = 0;
    Color bannerColor{232, 192, 48, 255};
    float shake = 0, hurt = 0, xpPop = 0;
    int xpPopValue = 0;
    std::string tip;             // tutorial card text
    float tipT = 0;
    std::vector<std::string> tipQueue;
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
    float hp = 4;
    bool aware = false;          // hostile digger noticed the player (noise / sight)
    float walk = 0;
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

    // ---- survival layer (survival.cpp): gas, radiation, flooding, battery, filters, bleeding, noise
    void placeHazards();                        // after generateShelters (own RNG: layouts unchanged)
    void updateSurvival(float dt);
    bool maskProtects() const;                  // worn mask (not broken) with filter life left
    float maskLeak() const;                     // 0 = sealed .. 1 = no protection
    void damage(float amount, const std::string& cause, bool canBleed = false);
    int lightCond() const;                      // condition of the usable light (3 = none)
    bool lightWorks() const;                    // light switched on, not broken, battery left
    void toggleLight();
    void toggleMask();                          // quick button: wear/remove the best mask
    void quickHeal();                           // quick button: bandage / medkit / antirad
    float batteryDrainMul() const;
    float filterDrainMul() const;
    // ---- creatures (creatures.cpp)
    void spawnRats(Shelter& s);
    void clearRats();
    void updateCreatures(float dt);
    float meleeDamage() const;                  // 0 = bare hands (cannot fight)
    void hitRat(int i);
    void hitDigger();
    // ---- progression (progression.cpp): xp, perks, upgrades, achievements, contracts, collector, tips
    void addXp(int v, const std::string& why = "");
    int xpForNext() const;
    bool hasPerk(const std::string& id) const { return prog.perks.count(id) != 0; }
    bool takePerk(const std::string& id);
    void stat(const std::string& k, int add = 1);
    int statv(const std::string& k) const;
    void unlock(const std::string& id);
    void checkAchievements();
    void tutorialTick(float dt);
    void showTip(int bit, const std::string& text);
    void feedItem(const std::string& item, const std::string& text = "");
    void showBanner(const std::string& title, const std::string& sub, Color c);
    void refreshContracts();
    void openBoard();
    void contractEvent(ContractKind k, int shelter = -1);
    bool contractReady(const Contract& c) const;
    bool turnInContract(int i);
    void openCollector();
    void sellArtifact(int i);
    int artifactPrice(const std::string& n) const;
    void discoverShelter(int i, bool quiet = false);
    void onShelterEntered(Shelter& s);
    int sellBonus(int price) const;             // «Торгаш» perk
    void buildExtras();
    void placeDecals();                         // graffiti / posters / leaks (decals.cpp)                         // notice board, collector NPC, vault door (after hazards)
    void updateProgress(float dt);              // discovery, day change, achievements, tips
    // ---- story finale (story.cpp)
    std::string vaultCode() const;              // 4 digits, one per note 2..5
    void tryVault(const std::string& code);
    void enterVault();
    void finale();
    void openJournal(int tab = 0);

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
    Survival sv;
    Progress prog;
    std::vector<Rat> rats;
    std::vector<Contract> contracts;
    int contractsDay = 0;
    std::string collectorWants;       // artifact the collector pays double for today
    int collectorDay = 0;
    Feedback fx;
    float swingT = 0;                 // melee swing animation of the held item
    float glowTimer = 0;              // chem light remaining
    bool seated = false;
    Vector3 seatReturn{};

    // UI
    Screen screen = Screen::Menu;
    std::unique_ptr<ui::Hud> hud;
    std::unique_ptr<ui::PanelUI> panel;
    std::unique_ptr<ui::StoryUI> storyUI;
    std::unique_ptr<ui::MenuUI> menu;
    std::unique_ptr<ui::JournalUI> journal;
    std::unique_ptr<ui::KeypadUI> keypad;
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
