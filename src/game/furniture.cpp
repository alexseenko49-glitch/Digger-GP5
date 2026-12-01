// Furniture placement with the hammer in the apartment (port of put/placeAt/hamm).
#include "game/game.h"
#include <algorithm>
#include "game/items.h"
#include "game/ui/panel.h"
#include "game/zone_builder.h"
#include "models/models.h"
#include "raymath.h"
#include <cmath>
#include <set>

namespace game {

bool Game::placeFurniture(const std::string& n, float x, float z, float A, bool quiet, const std::vector<InvItem>* fridge) {
    const gfx::MeshSet* ms = models::furnitureModel(n);
    if (!ms) return false;
    Matrix xf = MatrixMultiply(MatrixRotateY(A), MatrixTranslate(x, 300, z));
    // rotated bounds (quarter turns)
    BoundingBox lb = ms->bounds;
    Vector3 c[4] = {{lb.min.x, 0, lb.min.z}, {lb.max.x, 0, lb.min.z}, {lb.min.x, 0, lb.max.z}, {lb.max.x, 0, lb.max.z}};
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (auto& p : c) {
        Vector3 q = Vector3Transform(p, xf);
        x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z);
    }
    bool rug = n == "Ковёр";
    if (!quiet) {
        Vector3 P = player.pos;
        if (!rug && P.x > x0 - 0.8f && P.x < x1 + 0.8f && P.z > z0 - 0.8f && P.z < z1 + 0.8f) return msg("Слишком близко: отойди на шаг и бей снова"), false;
        if (!rug && x1 > 98.4f && x0 < 101.6f && z1 > 2.4f) return msg("Не загораживай дверь из квартиры"), false;
    }
    Placed rec;
    rec.name = n;
    rec.x = x;
    rec.z = z;
    rec.a = A;
    if (fridge) rec.fridge = *fridge;
    rec.prop = world.addProp("ap", ms, xf);
    if (!rug) rec.rect = world.addRect("ap", {x0, x1, z0, z1});
    std::string hintText = n == "Верстак" ? "Верстак (крафт; убрать: молоток + присесть)"
                         : n == "Холодильник" ? "Холодильник (открыть; убрать: молоток + присесть)"
                         : items::isSeat(n) ? n + " (сесть/лечь; убрать молотком)"
                                            : n + " (убрать молотком)";
    int key = rec.prop;
    float h = std::max(0.3f, lb.max.y - lb.min.y);
    rec.act = world.addInteract("ap", {{x0, 300, z0}, {x1, 300 + h, z1}}, hintText, [this, key, n]() {
        int idx = -1;
        for (size_t i = 0; i < placed.size(); i++) if (placed[i].prop == key) idx = (int)i;
        if (idx < 0) return;
        bool hammerCrouch = hand == "Молоток" && player.crouch;
        if (n == "Верстак" && !hammerCrouch) return openWorkbench();
        if (n == "Холодильник" && !hammerCrouch) return openFridge(&placed[idx].fridge, "Холодильник (" + std::to_string(placed[idx].fridge.size()) + "/16)");
        if (items::isSeat(n) && hand != "Молоток") {
            Placed& p = placed[idx];
            seatReturn = player.pos;
            seated = true;
            busy = true;
            bool lie = n == "Кровать" || n == "Диван";
            player.pos = {p.x, 300 + (lie ? 1.05f : 1.2f), p.z};
            player.pitch = lie ? 0.5f : 0;
            return msg(std::string(lie ? "Ты лёг" : "Ты сел") + ". «Действие» — встать", 3.5f);
        }
        if (hand != "Молоток") return msg("Чтобы убрать, возьми молоток в руку");
        if (!placed[idx].fridge.empty()) return msg("Сначала вынь всё из холодильника");
        removeFurniture(idx);
    });
    placed.push_back(rec);
    return true;
}

void Game::removeFurniture(int i) {
    if (i < 0 || i >= (int)placed.size()) return;
    Placed p = placed[i];
    world.removeProp(p.prop);
    world.removeInteract(p.act);
    if (p.rect) world.removeRect("ap", p.rect);
    placed.erase(placed.begin() + i);
    inv.add(p.name);
    msg("Убрано: " + p.name);
}

void Game::hammerAction() {
    if (zone != "ap") return msg("Мебель ставят молотком в своей квартире");
    std::vector<std::string> L;
    std::set<std::string> seen;
    for (auto& it : inv.items)
        if (items::isFurniture(it.name) && !seen.count(it.name)) { L.push_back(it.name); seen.insert(it.name); }
    if (L.empty()) return msg("Нет мебели. Купи в магазине «Мебель» на улице");
    auto put = [this](const std::string& n) {
        if (cond("Молоток") > 2) return msg("Молоток сломан: почини в БТА");
        float A = std::round(player.yaw / (PI / 2)) * PI / 2;
        float x = std::clamp(player.pos.x - std::sin(player.yaw) * 2.2f, 71.6f, 104.4f);
        float z = std::clamp(player.pos.z - std::cos(player.yaw) * 2.2f, -12.6f, 3.6f);
        if (!placeFurniture(n, x, z, A, false)) return;
        inv.remove(n);
        wearItem("Молоток", 0.06f);
        msg("Бам-бам! Поставлено: " + n);
        save();
    };
    if (L.size() == 1) return put(L[0]);
    busy = true;
    ui::PanelDef d;
    d.title = "Что поставить?";
    d.entries = [this, put]() {
        std::vector<ui::PanelEntry> v;
        std::set<std::string> s2;
        for (auto& it : inv.items) {
            if (!items::isFurniture(it.name) || s2.count(it.name)) continue;
            s2.insert(it.name);
            ui::PanelEntry e;
            e.item = it.name;
            std::string n = it.name;
            e.pick = [this, put, n]() { panel->close(); put(n); };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

}  // namespace game
