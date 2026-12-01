// Workbench crafting from shelter materials (port of the original RCP recipes).
#include "game/game.h"
#include <algorithm>
#include "game/items.h"
#include "game/ui/panel.h"
#include "core/sfx.h"

namespace game {

static int upgradeLevel(const Game& g, const std::string& id) {
    return id == "flash" ? g.prog.upFlash : id == "bag" ? g.prog.upBag : id == "mask" ? g.prog.upMask : 0;
}

bool Game::canCraft(int r) const {
    const auto& rc = items::recipes();
    if (r < 0 || r >= (int)rc.size()) return false;
    if (!rc[r].upgrade.empty() && upgradeLevel(*this, rc[r].upgrade) != rc[r].level - 1) return false;
    for (auto& [m, k] : rc[r].needs) if (inv.count(m) < k) return false;
    return true;
}

bool Game::craft(int r) {
    const auto& rc = items::recipes();
    if (r < 0 || r >= (int)rc.size()) return false;
    const auto& R = rc[r];
    if (!R.upgrade.empty()) {
        int lv = upgradeLevel(*this, R.upgrade);
        if (lv >= R.level) { msg("Уже улучшено: " + R.result); return false; }
        if (lv < R.level - 1) { msg("Сначала предыдущее улучшение"); return false; }
    }
    if (!canCraft(r)) {
        std::string miss;
        for (auto& [m, k] : R.needs)
            if (inv.count(m) < k) miss += (miss.empty() ? "" : ", ") + m + " ×" + std::to_string(k - inv.count(m));
        msg("Не хватает: " + miss);
        return false;
    }
    if (!R.upgrade.empty()) {
        for (auto& [m, k] : R.needs) for (int i = 0; i < k; i++) inv.remove(m);
        if (R.upgrade == "flash") prog.upFlash = R.level;
        else if (R.upgrade == "bag") { prog.upBag = R.level; inv.extra = prog.upBag * 3; }
        else if (R.upgrade == "mask") prog.upMask = R.level;
        stat("crafted");
        addXp(30, "Улучшение");
        core::sfx::play(core::sfx::Id::LevelUp, 0.5f, 1.3f);
        msg("Улучшение готово: " + R.result);
        save();
        return true;
    }
    // ingredients free space; result needs room
    int freed = 0;
    for (auto& [m, k] : R.needs) freed += k;
    if (inv.used() - freed + R.count > inv.capacity()) { full(); return false; }
    for (auto& [m, k] : R.needs) for (int i = 0; i < k; i++) inv.remove(m);
    for (int i = 0; i < R.count; i++) inv.add(R.result);
    stat("crafted");
    addXp(8, "Верстак");
    core::sfx::play(core::sfx::Id::Hit, 0.4f, 1.8f);
    msg("Собрано на верстаке: " + R.result + (R.count > 1 ? " ×" + std::to_string(R.count) : ""));
    save();
    return true;
}

void Game::openWorkbench() {
    busy = true;
    ui::PanelDef d;
    d.title = "Верстак";
    d.footer = "Материалы ищи в убежищах. «↑» — улучшения снаряжения (навсегда). Тапни рецепт, чтобы собрать.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        const auto& rc = items::recipes();
        for (size_t r = 0; r < rc.size(); r++) {
            ui::PanelEntry e;
            e.item = rc[r].result;
            if (rc[r].count > 1) e.title = rc[r].result + " ×" + std::to_string(rc[r].count);
            if (!rc[r].upgrade.empty()) {
                e.item = rc[r].upgrade == "flash" ? "Фонарик" : rc[r].upgrade == "bag" ? "Рюкзак" : "Фильтр";
                e.title = "↑ " + rc[r].result;
                int lv = upgradeLevel(*this, rc[r].upgrade);
                if (lv >= rc[r].level) { e.sub = "улучшено"; e.disabled = true; v.push_back(e); continue; }
                if (lv < rc[r].level - 1) { e.sub = "сначала предыдущее улучшение"; e.disabled = true; v.push_back(e); continue; }
            }
            for (size_t k = 0; k < rc[r].needs.size(); k++) {
                auto& [m, n] = rc[r].needs[k];
                e.sub += (k ? " · " : "") + m + " " + std::to_string(std::min(inv.count(m), n)) + "/" + std::to_string(n);
            }
            e.highlight = canCraft((int)r);
            e.pick = [this, r]() { craft((int)r); };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

}  // namespace game
