// Shops: buying (БТА counter, Четверочка shelves, hammer), БТА clerk (bags + repair),
// LambARDd (sell gas masks), furniture catalog, fridge storage.
#include "game/game.h"
#include <algorithm>
#include "game/items.h"
#include "game/ui/panel.h"
#include "core/sfx.h"
#include <cmath>

namespace game {

void Game::buy(const std::string& n, int p) {
    if (full()) return;
    if (items::isUnique(n) && inv.has(n)) return msg("Уже куплено");
    if (money < p) return msg("Не хватает денег");
    money -= p;
    core::sfx::play(core::sfx::Id::Coin, 0.5f, 0.8f);
    if (items::isUnique(n)) give(n, n == "Фонарик");
    else inv.add(n);
    msg("Куплено: " + n + " за " + std::to_string(p) + " грн");
}

void Game::buyFurniture(const std::string& n) {
    int p = items::furniturePrice(n);
    if (money < p) return msg("Не хватает денег: " + n + " — " + std::to_string(p) + " грн");
    money -= p;
    inv.add(n);
    msg("Куплено: " + n + ". Неси домой, бери молоток и ставь");
}

void Game::sellMask(int i) {
    if (i < 0 || i >= (int)inv.items.size()) return;
    std::string n = inv.items[i].name;
    if (worn == n && inv.count(n) == 1) return msg("Сначала сними противогаз");
    double p = items::sellPrice(n, inv.items[i].cond);
    inv.removeAt(i);
    int f = inv.indexOf("Фильтр");
    if (f < 0) p /= 2; else inv.removeAt(f);
    int pr = sellBonus((int)std::lround(p));
    money += pr;
    stat("earned", pr);
    addXp(std::max(3, pr / 15), "Продажа");
    core::sfx::play(core::sfx::Id::Coin, 0.8f);
    if (hand == n && !inv.has(n)) setHand("");
    msg("Продан " + n + " за " + std::to_string(pr) + " грн" + (f < 0 ? " (без фильтра вдвое дешевле)" : ""));
}

void Game::openBtaShop() {
    busy = true;
    ui::PanelDef d;
    d.title = "БТА: рюкзаки и ремонт";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        auto& bags = items::bags();
        for (int l = inv.bag.level + 1; l < (int)bags.size(); l++) {
            ui::PanelEntry e;
            e.item = "Рюкзак";
            e.title = bags[l].name;
            e.sub = std::to_string(bags[l].price) + " грн · " + std::to_string(bags[l].capacity) + " мест";
            e.pick = [this, l]() {
                int p = items::bags()[l].price;
                if (money < p) return msg("Не хватает денег: " + std::to_string(p) + " грн");
                money -= p;
                inv.bag = {l, 0};
                msg("Куплен: " + std::string(items::bags()[l].name));
            };
            v.push_back(e);
        }
        for (size_t i = 0; i < inv.items.size(); i++) {
            const InvItem& it = inv.items[i];
            if (!items::tracksCondition(it.name) || it.cond <= 0) continue;
            ui::PanelEntry e;
            e.item = it.name;
            e.sub = "ремонт " + std::to_string(items::repairPrice(it.name, it.cond)) + " грн · " + items::conditionLabel(it.name, it.cond);
            e.pick = [this, i]() {
                if (i >= inv.items.size()) return;
                int p = items::repairPrice(inv.items[i].name, inv.items[i].cond);
                if (money < p) return msg("Не хватает денег: " + std::to_string(p) + " грн");
                money -= p;
                inv.items[i].cond = 0;
                msg("Починено: " + inv.items[i].name);
            };
            v.push_back(e);
        }
        if (inv.bag.cond) {
            ui::PanelEntry e;
            e.item = "Рюкзак";
            e.title = std::string("Рюкзак: ") + items::bags()[inv.bag.level].name;
            e.sub = "ремонт " + std::to_string(inv.bag.cond * 40) + " грн · " + items::conditionLabel("Рюкзак", inv.bag.cond);
            e.pick = [this]() {
                int p = inv.bag.cond * 40;
                if (money < p) return msg("Не хватает денег: " + std::to_string(p) + " грн");
                money -= p;
                inv.bag.cond = 0;
                msg("Рюкзак зашит");
            };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

void Game::openSellPanel() {
    busy = true;
    ui::PanelDef d;
    d.title = "Продать противогаз";
    d.footer = "С фильтром — полная цена, без фильтра — вдвое дешевле.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        for (size_t i = 0; i < inv.items.size(); i++) {
            const InvItem& it = inv.items[i];
            if (!items::isMask(it.name)) continue;
            ui::PanelEntry e;
            e.item = it.name;
            e.sub = std::to_string(sellBonus(items::sellPrice(it.name, it.cond))) + " грн · " + items::conditionLabel(it.name, it.cond);
            e.pick = [this, i]() { sellMask((int)i); };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

void Game::openFurnitureCatalog() {
    busy = true;
    ui::PanelDef d;
    d.title = "Каталог мебели";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        for (auto& [n, p] : items::furnitureList()) {
            ui::PanelEntry e;
            e.item = n;
            e.sub = std::to_string(p) + " грн";
            e.disabled = money < p;
            std::string nm = n;
            e.pick = [this, nm]() { buyFurniture(nm); };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

void Game::openFridge(std::vector<InvItem>* st, const std::string& title) {
    busy = true;
    ui::PanelDef d;
    d.title = title;
    d.entries = [this, st]() {
        std::vector<ui::PanelEntry> v;
        for (size_t i = 0; i < st->size(); i++) {
            ui::PanelEntry e;
            e.item = (*st)[i].name;
            e.sub = "взять";
            e.highlight = true;
            e.pick = [this, st, i]() {
                if (full() || i >= st->size()) return;
                inv.items.push_back((*st)[i]);
                st->erase(st->begin() + i);
            };
            v.push_back(e);
        }
        for (size_t i = 0; i < inv.items.size(); i++) {
            if (items::isFurniture(inv.items[i].name)) continue;
            ui::PanelEntry e;
            e.item = inv.items[i].name;
            e.sub = "положить";
            e.pick = [this, st, i]() {
                if (st->size() >= 16) return msg("Холодильник полон");
                if (i >= inv.items.size()) return;
                if (hand == inv.items[i].name && inv.count(hand) == 1) hand.clear();
                if (worn == inv.items[i].name && inv.count(worn) == 1) worn.clear();
                st->push_back(inv.items[i]);
                inv.removeAt((int)i);
            };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

}  // namespace game
