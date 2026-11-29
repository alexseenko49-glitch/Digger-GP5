#include "game/items.h"
#include <algorithm>
#include <cmath>

namespace game::items {

const std::map<std::string, int>& maskPrices() {
    static const std::map<std::string, int> m = {{"ГП-5", 50}, {"ГП-7", 100}, {"ПДФ-6", 300}, {"ДП-6М", 200},
                                                 {"РПГ-67", 30}, {"ГП-9", 150}, {"ПМК-3", 250}};
    return m;
}
bool isMask(const std::string& n) { return maskPrices().count(n) != 0; }
int maskPrice(const std::string& n) { auto it = maskPrices().find(n); return it == maskPrices().end() ? 0 : it->second; }

const std::map<std::string, Food>& foods() {
    static const std::map<std::string, Food> f = {
        {"Хлеб", {25, 0, 15}}, {"Колбаса", {35, 0, 45}}, {"Консервы", {30, 0, 30}}, {"Шоколад", {15, 0, 20}},
        {"Вода", {0, 35, 12}}, {"Лимонад", {5, 25, 20}}, {"Молоко", {10, 20, 25}}, {"Чипсы", {15, -5, 25}}};
    return f;
}
bool isFood(const std::string& n) { return foods().count(n) != 0; }
std::vector<std::string> foodNames() { return {"Хлеб", "Колбаса", "Консервы", "Шоколад", "Вода", "Лимонад", "Молоко", "Чипсы"}; }

static const std::vector<std::string> kUnique = {"Гаечный ключ", "Фонарик", "Молоток", "Лом", "Компас ГО", "Налобник"};
bool isUnique(const std::string& n) { return std::find(kUnique.begin(), kUnique.end(), n) != kUnique.end(); }
bool neverInHand(const std::string& n) { return n == "Компас ГО" || n == "Налобник"; }

bool tracksCondition(const std::string& n) {
    return isMask(n) || n == "Гаечный ключ" || n == "Фонарик" || n == "Лом" || n == "Молоток" || n == "Налобник";
}

std::string conditionLabel(const std::string& n, int c) {
    static const char* a[4] = {"Целый", "Почти целый", "Порвано", "Сломано"};
    static const char* b[4] = {"Целый", "Почти целый", "Ржавый", "Сломан"};
    c = std::clamp(c, 0, 3);
    return (isMask(n) || n == "Рюкзак") ? a[c] : b[c];
}

int repairPrice(const std::string& n, int cond) {
    return (int)std::lround((isMask(n) ? maskPrice(n) * 0.25 : 15.0) * cond);
}

int sellPrice(const std::string& m, int cond) {
    static const double k[4] = {1, 0.75, 0.45, 0.15};
    return (int)std::lround(maskPrice(m) * k[std::clamp(cond, 0, 3)]);
}

const std::vector<BagDef>& bags() {
    static const std::vector<BagDef> b = {{"Карманы", 10, 0}, {"Школьный рюкзак", 16, 120}, {"Походный рюкзак", 24, 350}, {"Рюкзак диггера", 36, 900}};
    return b;
}
int bagCapacity(int level, int cond) {
    static const double k[4] = {1, 1, 0.75, 0.5};
    level = std::clamp(level, 0, 3);
    return (int)std::floor(bags()[level].capacity * k[std::clamp(cond, 0, 3)]);
}

const std::vector<std::pair<std::string, int>>& btaStock() {
    static const std::vector<std::pair<std::string, int>> s = {{"Гаечный ключ", 10}, {"Фонарик", 40}, {"Фильтр", 30}, {"Аптечка", 60},
                                                                {"Лом", 120}, {"Компас ГО", 70}, {"Химсвет", 25}, {"Налобник", 90}};
    return s;
}

const std::vector<std::pair<std::string, int>>& furnitureList() {
    static const std::vector<std::pair<std::string, int>> f = {
        {"Диван", 350}, {"Кресло", 180}, {"Стол", 150}, {"Шкаф", 220}, {"Кровать", 300}, {"Аквариум", 600}, {"Пианино", 1200},
        {"Лампа", 60}, {"Ковёр", 80}, {"Холодильник", 450}, {"Стул", 60}, {"Картина", 450}, {"Золотой унитаз", 5000}, {"Верстак", 250}};
    return f;
}
bool isFurniture(const std::string& n) {
    for (auto& [k, p] : furnitureList()) if (k == n) return true;
    return false;
}
int furniturePrice(const std::string& n) {
    for (auto& [k, p] : furnitureList()) if (k == n) return p;
    return 0;
}
bool isSeat(const std::string& n) { return n == "Кровать" || n == "Диван" || n == "Кресло" || n == "Стул"; }

const std::vector<std::string>& materialPool() {
    static const std::vector<std::string> m = {"Металл", "Металл", "Резина", "Ткань", "Стекло", "Активированный уголь", "Химреагент", "Пластик"};
    return m;
}
bool isMaterial(const std::string& n) { return std::find(materialPool().begin(), materialPool().end(), n) != materialPool().end(); }
std::string materialDescription(const std::string& n) {
    static const std::map<std::string, std::string> d = {
        {"Металл", "Обломки металла: арматура, листы, детали"}, {"Резина", "Резиновые обрезки: маски, шланги, прокладки"},
        {"Ткань", "Плотная ткань для подшлемников и фильтров"}, {"Стекло", "Стёкла и линзы для очков противогаза"},
        {"Активированный уголь", "Сорбент: основа любого фильтра"}, {"Химреагент", "Реактив для химсвета"},
        {"Пластик", "Пластик: корпуса и клапаны"}};
    auto it = d.find(n);
    return it == d.end() ? "" : it->second;
}

const std::vector<Recipe>& recipes() {
    static const std::vector<Recipe> r = {
        {"Фильтр", 1, {{"Металл", 1}, {"Активированный уголь", 1}, {"Ткань", 1}}},
        {"ГП-5", 1, {{"Резина", 2}, {"Стекло", 2}, {"Металл", 1}, {"Ткань", 1}}},
        {"ГП-7", 1, {{"Резина", 3}, {"Стекло", 2}, {"Металл", 2}, {"Пластик", 1}, {"Фильтр", 1}}},
        {"Химсвет", 2, {{"Стекло", 1}, {"Химреагент", 1}}}};
    return r;
}

std::string glyph(const std::string& n) {
    if (isMask(n)) return "ГП";
    if (n.empty()) return "?";
    // first UTF-8 character
    size_t len = 1;
    unsigned char c = (unsigned char)n[0];
    if (c >= 0xF0) len = 4; else if (c >= 0xE0) len = 3; else if (c >= 0xC0) len = 2;
    return n.substr(0, len);
}

}  // namespace game::items
