// Backpack panel and item use (port of the original invp()).
#include "game/game.h"
#include <algorithm>
#include "game/items.h"
#include "game/ui/panel.h"
#include "core/sfx.h"

namespace game {

void Game::openBackpack() {
    if (busy || paused || dead) return;
    busy = true;
    ui::PanelDef d;
    d.title = "Рюкзак (тапни: в руку / съесть)";
    d.footer = "Противогаз: тапни дважды, чтобы надеть (или кнопка «Противогаз»). Мебель ставят молотком дома.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        for (size_t i = 0; i < inv.items.size(); i++) {
            const InvItem& it = inv.items[i];
            ui::PanelEntry e;
            e.item = it.name;
            std::vector<std::string> parts;
            if (worn == it.name && (int)i == inv.indexOf(it.name)) parts.push_back("надет");
            else if (hand == it.name && (int)i == inv.indexOf(it.name)) parts.push_back("в руке");
            if (items::tracksCondition(it.name)) parts.push_back(items::conditionLabel(it.name, it.cond));
            if (items::isMask(it.name)) parts.push_back(std::to_string(items::maskPrice(it.name)) + " грн");
            if (items::isFood(it.name)) {
                auto f = items::foods().at(it.name);
                parts.push_back("еда +" + std::to_string(f.hunger) + " · вода " + (f.thirst >= 0 ? "+" : "") + std::to_string(f.thirst));
            }
            if (items::isMaterial(it.name)) parts.push_back(items::materialDescription(it.name));
            if (items::isArtifact(it.name)) parts.push_back(std::string(items::rarityName(items::rarity(it.name))) + " · " + std::to_string(artifactPrice(it.name)) + " грн");
            if (it.name == "Батарейки") parts.push_back("фонарь " + std::to_string((int)sv.battery) + "% → 100%");
            if (it.name == "Бинт") parts.push_back("останавливает кровь, +15");
            if (it.name == "Антирад") parts.push_back("доза −45");
            for (size_t k = 0; k < parts.size(); k++) e.sub += (k ? " · " : "") + parts[k];
            e.highlight = hand == it.name || worn == it.name;
            e.rarity = items::rarity(it.name);
            e.pick = [this, i]() { useItem((int)i); };
            v.push_back(e);
        }
        ui::PanelEntry bagE;
        bagE.item = "Рюкзак";
        bagE.title = items::bags()[inv.bag.level].name;
        bagE.sub = std::to_string(inv.used()) + "/" + std::to_string(inv.capacity()) + " · " + items::conditionLabel("Рюкзак", inv.bag.cond);
        bagE.disabled = true;
        v.push_back(bagE);
        return v;
    };
    panel->open(d);
}

void Game::useItem(int i) {
    if (i < 0 || i >= (int)inv.items.size()) return;
    const std::string n = inv.items[i].name;
    if (items::isFurniture(n)) return msg("Мебель ставят молотком в своей квартире");
    if (n == "Компас ГО") return msg("Компас работает сам: стрелка справа сверху ведёт к ближайшему люку");
    if (n == "Налобник") { flashOn = !flashOn; return msg(flashOn ? "Налобник включён" : "Налобник выключен"); }
    if (n == "Батарейки") {
        if (sv.battery >= 99) return msg("Батарея и так полная");
        inv.removeAt(i);
        sv.battery = 100;
        core::sfx::play(core::sfx::Id::Click, 0.7f);
        return msg("Батарейки заменены: фонарь 100%");
    }
    if (n == "Бинт") {
        if (!sv.bleeding && hp >= 100) return msg("Перевязывать нечего");
        inv.removeAt(i);
        sv.bleeding = false;
        hp = std::min(100.0f, hp + 15);
        return msg("Перевязался: кровь остановлена");
    }
    if (n == "Антирад") {
        if (sv.rad <= 0) return msg("Доза и так нулевая");
        inv.removeAt(i);
        sv.rad = std::max(0.0f, sv.rad - 45);
        return msg("Антирад принят: доза " + std::to_string((int)sv.rad));
    }
    if (n == "Счётчик радиации") return msg(sv.radRate > 0 ? "Счётчик трещит! Доза: " + std::to_string((int)sv.rad) : "Фон в норме. Накоплено: " + std::to_string((int)sv.rad));
    if (items::isArtifact(n)) {
        const items::Artifact* a = items::artifact(n);
        return msg(n + " · " + items::rarityName(a->rarity) + ". " + a->desc + ". Продать — коллекционеру в «LambARDd»", 5);
    }
    if (n == "Химсвет") {
        Zone& z = curZone();
        if (z.kind != ZoneKind::Dark) return msg("Химсвет нужен под землёй");
        if (z.lit || glowTimer > 0) return msg("Здесь и так светло");
        inv.removeAt(i);
        glowTimer = 60;
        return msg("Химсвет вспыхнул: вокруг светло целую минуту");
    }
    if (items::isFood(n)) {
        auto f = items::foods().at(n);
        inv.removeAt(i);
        hunger = std::min(100.0f, hunger + f.hunger);
        thirst = std::max(0.0f, std::min(100.0f, thirst + f.thirst));
        if (hand == n && !inv.has(n)) hand.clear();
        return msg("Съедено: " + n);
    }
    if (n == "Аптечка") {
        if (hp >= 100 && !sv.bleeding) return msg("Здоровье полное");
        inv.removeAt(i);
        hp = std::min(100.0f, hp + 50);
        sv.bleeding = false;
        return msg("Аптечка использована: +50 здоровья");
    }
    if (items::isMask(n) && hand == n) {
        worn = worn == n ? "" : n;
        if (!worn.empty()) setHand(""); else setHand(n);
        if (!worn.empty() && sv.filter <= 0 && inv.has("Фильтр")) {
            inv.remove("Фильтр");
            sv.filter = 100;
            return msg("Противогаз надет, фильтр вкручен");
        }
        return msg(!worn.empty() ? (sv.filter > 0 ? "Противогаз надет" : "Противогаз надет, но без фильтра он не защитит!") : "Противогаз снят");
    }
    if (n == "Фонарик" && hand == n) { flashOn = !flashOn; return msg(flashOn ? "Фонарик включён" : "Фонарик выключен"); }
    if (!worn.empty()) worn.clear();
    setHand(hand == n && n != "Фонарик" ? "" : n);
    msg(items::isMask(n) ? "В руке. Тапни ещё раз, чтобы надеть" : hand.empty() ? "Руки свободны" : "В руке: " + n);
}

}  // namespace game
