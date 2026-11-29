// game/items.h — item database (ported from the original g1/g3/g4/g15 tables).
// Item identity = Russian name string (exactly as in the original; also the i18n key).
#pragma once
#include <map>
#include <string>
#include <vector>

namespace game::items {

// Gas masks: base sell price (PR)
const std::map<std::string, int>& maskPrices();
bool isMask(const std::string& n);
int maskPrice(const std::string& n);

// Food: {hunger, thirst} restore (FD) and shop price (FP)
struct Food { int hunger, thirst, price; };
const std::map<std::string, Food>& foods();
bool isFood(const std::string& n);
std::vector<std::string> foodNames();   // in the original order

// Unique tools (UNI) — only one can be owned; NH = never held in hand
bool isUnique(const std::string& n);
bool neverInHand(const std::string& n);

// Items whose condition is tracked (TRK)
bool tracksCondition(const std::string& n);
// Condition label: masks/backpack: Целый/Почти целый/Порвано/Сломано; tools: ...Ржавый/Сломан
std::string conditionLabel(const std::string& n, int c);
int repairPrice(const std::string& n, int cond);    // RP
int sellPrice(const std::string& mask, int cond);   // PR * [1,.75,.45,.15][cond]

// Backpacks (BAGS): name, capacity, price
struct BagDef { const char* name; int capacity; int price; };
const std::vector<BagDef>& bags();
int bagCapacity(int level, int cond);

// BTA shop counter (item, price)
const std::vector<std::pair<std::string, int>>& btaStock();

// Furniture (FUR): price
const std::vector<std::pair<std::string, int>>& furnitureList();
bool isFurniture(const std::string& n);
int furniturePrice(const std::string& n);
bool isSeat(const std::string& n);

// Crafting materials found in shelters (MATS, with metal twice for weighting) + descriptions
const std::vector<std::string>& materialPool();
bool isMaterial(const std::string& n);
std::string materialDescription(const std::string& n);

// Workbench recipes (RCP): result, count, ingredients
struct Recipe { std::string result; int count; std::vector<std::pair<std::string, int>> needs; std::string upgrade; int level = 0; };
const std::vector<Recipe>& recipes();

// Workbench upgrades (recipes with `upgrade` set produce no item but raise a level)
struct Upgrade { std::string id, name, desc; int maxLevel; };
const std::vector<Upgrade>& upgrades();

// ---- consumables added for the survival layer
// "Батарейки" (flashlight battery 100%), "Бинт" (stops bleeding, +15 hp), "Антирад" (-45 dose)
bool isConsumable(const std::string& n);

// ---- artifacts / collectibles with rarity tiers (sold to the collector in LambARDd)
enum Rarity { Common = 0, Uncommon, Rare, Epic, Legendary };
struct Artifact { std::string name; int rarity; int price; std::string desc; };
const std::vector<Artifact>& artifacts();
const Artifact* artifact(const std::string& n);
bool isArtifact(const std::string& n);
int rarity(const std::string& n);              // -1 = not an artifact
const char* rarityName(int r);                 // "Обычный" .. "Легендарный"
unsigned rarityColor(int r);                   // 0xRRGGBB
// random artifact for a loot roll: tier 0..4 of the shelter, luck multiplier (perk)
std::string rollArtifact(float u, int tier, float luck);

// Short glyph used when no icon texture exists (UI fallback)
std::string glyph(const std::string& n);

}  // namespace game::items
