// Workbench crafting from shelter materials (port of the original RCP recipes).
#include "game/game.h"
#include "game/items.h"
#include "game/ui/panel.h"

namespace game {

bool Game::canCraft(int r) const {
    const auto& rc = items::recipes();
    if (r < 0 || r >= (int)rc.size()) return false;
    for (auto& [m, k] : rc[r].needs) if (inv.count(m) < k) return false;
    return true;
}

bool Game::craft(int r) {
    const auto& rc = items::recipes();
    if (r < 0 || r >= (int)rc.size()) return false;
    const auto& R = rc[r];
    if (!canCraft(r)) {
        std::string miss;
        for (auto& [m, k] : R.needs)
            if (inv.count(m) < k) miss += (miss.empty() ? "" : ", ") + m + " ×" + std::to_string(k - inv.count(m));
        msg("Не хватает: " + miss);
        return false;
    }
    // ingredients free space; result needs room
    int freed = 0;
    for (auto& [m, k] : R.needs) freed += k;
    if (inv.used() - freed + R.count > inv.capacity()) { full(); return false; }
    for (auto& [m, k] : R.needs) for (int i = 0; i < k; i++) inv.remove(m);
    for (int i = 0; i < R.count; i++) inv.add(R.result);
    msg("Собрано на верстаке: " + R.result + (R.count > 1 ? " ×" + std::to_string(R.count) : ""));
    save();
    return true;
}

void Game::openWorkbench() {
    busy = true;
    ui::PanelDef d;
    d.title = "Верстак";
    d.footer = "Материалы ищи в убежищах: ящики, верстаки, шкафчики. Тапни рецепт, чтобы собрать.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        const auto& rc = items::recipes();
        for (size_t r = 0; r < rc.size(); r++) {
            ui::PanelEntry e;
            e.item = rc[r].result;
            if (rc[r].count > 1) e.title = rc[r].result + " ×" + std::to_string(rc[r].count);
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
