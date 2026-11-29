// Survival layer: shelter hazards (gas rooms, radiation hotspots, flooded rooms), flashlight
// battery, gas-mask filters, radiation dose, bleeding, health regeneration, noise (stealth),
// footstep/ambience sound hooks.
//
// Hazards are placed after generateShelters() with a separate RNG, so shelter layouts stay
// identical for a seed. Shelter tier (danger 0..4) grows with distance from the player's home.
#include "game/game.h"
#include "game/items.h"
#include "game/placeholders.h"
#include "game/zone_builder.h"
#include "core/sfx.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace game {

static constexpr float UY = -50;
using core::sfx::Id;

void Game::placeHazards() {
    // tier by distance from home (entrance of the player's block at -20, -24)
    std::vector<int> order(shelters.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return std::hypot(shelters[a].x + 20, shelters[a].z + 24) < std::hypot(shelters[b].x + 20, shelters[b].z + 24);
    });
    for (size_t k = 0; k < order.size(); k++) shelters[order[k]].tier = (int)k;
    story.vault = order.empty() ? -1 : order.back();

    for (auto& S : shelters) {
        std::mt19937 r(seed * 7919u + 131u * (unsigned)S.index + 17u);
        auto u = [&]() { return std::uniform_real_distribution<float>(0, 1)(r); };
        std::vector<int> cand;
        for (size_t i = 0; i < S.rooms.size(); i++)
            if (S.rooms[i].type != "tech") cand.push_back((int)i);
        std::shuffle(cand.begin(), cand.end(), r);
        auto takeRoom = [&](std::initializer_list<const char*> prefer) -> int {
            for (const char* p : prefer)
                for (size_t k = 0; k < cand.size(); k++)
                    if (S.rooms[cand[k]].type == p) { int v = cand[k]; cand.erase(cand.begin() + k); return v; }
            if (cand.empty()) return -1;
            int v = cand.back();
            cand.pop_back();
            return v;
        };
        // gas rooms
        int nGas = S.tier == 0 ? 0 : S.tier <= 2 ? 1 : 2;
        for (int g = 0; g < nGas; g++) {
            int ri = takeRoom({"gm", "store", "toilet", "class"});
            if (ri < 0) break;
            const ShelterRoom& R = S.rooms[ri];
            Hazard h;
            h.kind = HazardKind::Gas;
            h.x0 = R.x0 + 0.2f; h.x1 = R.x1 - 0.2f; h.z0 = R.z0 + 0.2f; h.z1 = R.z1 - 0.2f;
            h.strength = 1 + S.tier * 0.15f;
            float w = h.x1 - h.x0, d = h.z1 - h.z0;
            h.prop = world.addProp(S.zone, &gasCloudMesh(std::round(w * 10) / 10, 3.6f, std::round(d * 10) / 10),
                                   MatrixTranslate((h.x0 + h.x1) / 2, UY + 0.02f, (h.z0 + h.z1) / 2));
            if (Prop* gp = world.prop(h.prop)) gp->visible = false;   // drawn as a gfx::FogVolume (render.cpp)
            S.hazards.push_back(h);
        }
        // flooded room
        if (S.tier >= 2) {
            int ri = takeRoom({"water", "toilet", "kitchen"});
            if (ri >= 0) {
                const ShelterRoom& R = S.rooms[ri];
                Hazard h;
                h.kind = HazardKind::Water;
                h.x0 = R.x0 + 0.2f; h.x1 = R.x1 - 0.2f; h.z0 = R.z0 + 0.2f; h.z1 = R.z1 - 0.2f;
                float w = h.x1 - h.x0, d = h.z1 - h.z0;
                h.prop = world.addProp(S.zone, &floodMesh(std::round(w * 10) / 10, std::round(d * 10) / 10),
                                       MatrixTranslate((h.x0 + h.x1) / 2, UY + 0.32f, (h.z0 + h.z1) / 2));
                S.hazards.push_back(h);
            }
        }
        // radiation hotspots: a leaking yellow barrel in a room
        int nRad = S.tier == 0 ? 0 : S.tier == 1 ? 1 : S.tier <= 3 ? 2 : 3;
        for (int g = 0; g < nRad; g++) {
            int ri = takeRoom({"store", "workshop", "radio", "empty"});
            if (ri < 0) break;
            const ShelterRoom& R = S.rooms[ri];
            for (int tries = 0; tries < 20; tries++) {
                float x = R.x0 + 1.2f + u() * (R.x1 - R.x0 - 2.4f), z = R.z0 + 1.2f + u() * (R.z1 - R.z0 - 2.4f);
                if (world.blocked(S.zone, x, z, 0.9f)) continue;
                Hazard h;
                h.kind = HazardKind::Radiation;
                h.x = x; h.z = z;
                h.r = 3.2f + u() * 1.5f;
                h.strength = 1.2f + S.tier * 0.45f + u() * 0.6f;
                h.prop = world.addProp(S.zone, &radBarrelMesh(), MatrixTranslate(x, UY, z));
                world.addRect(S.zone, {x - 0.35f, x + 0.35f, z - 0.35f, z + 0.35f});
                S.hazards.push_back(h);
                break;
            }
        }
    }
}

// ------------------------------------------------------------------ helpers
int Game::lightCond() const {
    if (hand == "Фонарик" && inv.cond("Фонарик") < 3) return inv.cond("Фонарик");
    if (inv.has("Налобник") && inv.cond("Налобник") < 3) return inv.cond("Налобник");
    return 3;
}
bool Game::lightWorks() const { return flashOn && lightCond() < 3 && sv.battery > 0; }

float Game::batteryDrainMul() const {
    float m = 1.0f - 0.25f * prog.upFlash;
    if (hasPerk("electric")) m *= 0.6f;
    return m;
}
float Game::filterDrainMul() const {
    float m = prog.upMask ? 1 / 1.6f : 1.0f;
    if (hasPerk("lungs")) m *= 0.6f;
    return m;
}

float Game::maskLeak() const {
    if (worn.empty() || sv.filter <= 0) return 1;
    int c = cond(worn);
    return c >= 3 ? 1.0f : c == 2 ? 0.5f : c == 1 ? 0.15f : 0.0f;
}
bool Game::maskProtects() const { return maskLeak() < 0.99f; }

void Game::damage(float amount, const std::string& cause, bool canBleed) {
    if (dead) return;
    if (hasPerk("tough")) amount *= 0.72f;
    hp -= amount;
    fx.hurt = std::min(1.0f, fx.hurt + 0.4f + amount / 30);
    fx.shake = std::max(fx.shake, std::min(0.5f, 0.12f + amount / 40));
    core::sfx::play(Id::Hurt, 0.8f, 0.9f + rand01() * 0.2f);
    if (canBleed && !sv.bleeding && rand01() < (hasPerk("tough") ? 0.15f : 0.3f)) {
        sv.bleeding = true;
        msg("Кровотечение! Перевяжись: бинт или аптечка", 4);
        showTip(9, "Кровотечение медленно отнимает здоровье. Кнопка «Лечение» (H) использует бинт или аптечку.");
    }
    if (hp <= 0) gameOver(cause);
}

void Game::toggleLight() {
    core::sfx::play(Id::Click, 0.6f);
    if (lightCond() >= 3) {
        flashOn = !flashOn;
        return msg(flashOn ? "Фонарик включён" : "Фонарик выключен");
    }
    if (sv.battery <= 0 && inv.has("Батарейки")) {
        inv.remove("Батарейки");
        sv.battery = 100;
        flashOn = true;
        return msg("Батарейки заменены: 100%");
    }
    flashOn = !flashOn;
    if (flashOn && sv.battery <= 0) return msg("Батарея села. Нужны батарейки (БТА или верстак)");
    msg(flashOn ? "Фонарик включён" : "Фонарик выключен");
}

void Game::toggleMask() {
    if (!worn.empty()) {
        msg("Противогаз снят");
        worn.clear();
        return;
    }
    int best = -1;
    for (size_t i = 0; i < inv.items.size(); i++) {
        const InvItem& it = inv.items[i];
        if (!items::isMask(it.name) || it.cond >= 3) continue;
        if (best < 0 || it.cond < inv.items[best].cond ||
            (it.cond == inv.items[best].cond && items::maskPrice(it.name) > items::maskPrice(inv.items[best].name)))
            best = (int)i;
    }
    if (best < 0) return msg(inv.maskCount() ? "Все противогазы сломаны — почини в БТА" : "Нет противогаза. Ищи в убежищах на складе ГО");
    worn = inv.items[best].name;
    if (hand == worn) hand.clear();
    if (sv.filter <= 0 && inv.has("Фильтр")) {
        inv.remove("Фильтр");
        sv.filter = 100;
        msg("Противогаз надет, фильтр вкручен: " + worn);
    } else if (sv.filter <= 0) {
        msg("Противогаз надет, но без фильтра он не защитит!");
    } else {
        msg("Противогаз надет: " + worn + " · фильтр " + std::to_string((int)sv.filter) + "%");
    }
    core::sfx::play(Id::Breath, 0.5f);
}

void Game::quickHeal() {
    auto use1 = [&](const std::string& n) {
        int i = inv.indexOf(n);
        if (i >= 0) useItem(i);
        return i >= 0;
    };
    if (sv.bleeding) {
        if (use1("Бинт") || use1("Аптечка")) return;
        return msg("Нечем перевязаться! Бинт — в БТА или на верстаке из ткани");
    }
    if (sv.rad >= 30 && use1("Антирад")) return;
    if (hp < 100) {
        if (hp > 70 && use1("Бинт")) return;
        if (use1("Аптечка") || use1("Бинт")) return;
        return msg("Нет аптечки или бинта");
    }
    if (sv.rad > 0 && use1("Антирад")) return;
    msg("Здоровье в порядке");
}

// ------------------------------------------------------------------ per-frame
void Game::updateSurvival(float dt) {
    if (dead) return;
    Shelter* S = inShelter() ? curShelter() : nullptr;
    bool frozen = busy && !descent.active;
    float px = player.pos.x, pz = player.pos.z;
    // ---- hazards around the player
    sv.inGas = sv.inWater = false;
    sv.radRate = 0;
    if (S && !descent.active) {
        for (auto& h : S->hazards) {
            bool in = px > h.x0 && px < h.x1 && pz > h.z0 && pz < h.z1;
            if (!h.seen) {
                float dist = h.kind == HazardKind::Radiation ? std::hypot(px - h.x, pz - h.z) - h.r
                                                             : std::hypot(std::max({h.x0 - px, 0.0f, px - h.x1}), std::max({h.z0 - pz, 0.0f, pz - h.z1}));
                if (dist < 5) h.seen = true;
            }
            if (h.kind == HazardKind::Gas && in) sv.inGas = true;
            else if (h.kind == HazardKind::Water && in) sv.inWater = true;
            else if (h.kind == HazardKind::Radiation) {
                float d = std::hypot(px - h.x, pz - h.z);
                if (d < h.r) sv.radRate += h.strength * (1 - d / h.r) * (1 - d / h.r) + 0.05f;
            }
        }
    }
    player.speedMul = sv.inWater ? 0.55f : 1.0f;
    if (frozen) return;

    // ---- gas
    if (sv.inGas) {
        float leak = maskLeak();
        if (!worn.empty() && sv.filter > 0) {
            sv.filter -= dt * 100.0f / 110.0f * filterDrainMul();
            if (sv.filter <= 0) {
                sv.filter = 0;
                if (inv.has("Фильтр")) {
                    inv.remove("Фильтр");
                    sv.filter = 100;
                    msg("Фильтр выработан — вкрутил новый. Осталось: " + std::to_string(inv.count("Фильтр")));
                } else {
                    msg("Фильтр выработан! Уходи из газа!", 4);
                }
            }
            if (rand01() < dt * 0.01f) wearItem(worn, 1.0f);
            sv.breathT -= dt;
            if (sv.breathT <= 0) { sv.breathT = 1.5f; core::sfx::play(Id::Breath, 0.35f); }
        }
        if (leak < 0.3f) sv.gasTime += dt;
        if (leak > 0.01f) {
            damage(dt * 7.5f * leak * (S ? 1 + S->tier * 0.1f : 1), "Ты задохнулся в газовом облаке.");
            fx.hurt = std::max(fx.hurt, 0.25f * leak);
            sv.coughT -= dt;
            if (sv.coughT <= 0) { sv.coughT = 1.4f + rand01(); core::sfx::play(Id::Cough, 0.8f, 0.9f + rand01() * 0.2f); }
        }
        if (worn.empty())
            showTip(5, "Газ! Надень противогаз кнопкой «Противогаз» (G). Он работает только с фильтром — фильтр расходуется в газе.");
        if (dead) return;
    }
    // ---- radiation
    if (sv.radRate > 0) {
        float k = worn.empty() ? 1.0f : 0.7f;
        sv.rad = std::min(100.0f, sv.rad + sv.radRate * k * dt);
        if (inv.has("Счётчик радиации")) {
            sv.geigerT -= dt;
            if (sv.geigerT <= 0) {
                sv.geigerT = 1.0f / (2 + sv.radRate * 14) * (0.4f + rand01() * 1.2f);
                core::sfx::play(Id::Geiger, 0.6f, 0.8f + rand01() * 0.5f);
            }
            showTip(6, "Счётчик щёлкает — рядом радиация. Доза копится, после 40 отнимает здоровье. «Антирад» выводит её.");
        } else if (sv.rad > 15) {
            showTip(7, "Тебя мутит и знобит… Похоже, радиация. Счётчик радиации продаётся в «БТА».");
        }
        if (sv.rad >= 100) return gameOver("Лучевая болезнь. Доза оказалась смертельной.");
    } else if (!inShelter()) {
        sv.rad = std::max(0.0f, sv.rad - dt * 0.05f);
    }
    if (sv.rad > 40) damage(dt * (sv.rad - 40) / 60 * 0.9f, "Лучевая болезнь. Доза оказалась смертельной.");
    // ---- bleeding / regeneration
    if (sv.bleeding) damage(dt * 0.9f, "Ты истёк кровью.");
    else if (hunger > 40 && thirst > 40 && sv.rad < 40 && !sv.inGas && hp < 100) hp = std::min(100.0f, hp + dt * 0.25f);
    if (dead) return;
    // ---- battery
    bool dark = curZone().kind == ZoneKind::Dark && !curZone().lit;
    if (lightWorks() && (dark || (zone == "out" && isNight()))) {
        float before = sv.battery;
        sv.battery = std::max(0.0f, sv.battery - dt * 100.0f / 360.0f * batteryDrainMul());
        if (before >= 20 && sv.battery < 20) {
            msg("Батарея фонаря садится: 20%", 3.5f);
            showTip(8, "Фонарь садится! Батарейки меняются в рюкзаке или кнопкой «Фонарь» (F), когда батарея пуста.");
        }
        if (before > 0 && sv.battery <= 0) msg(inv.has("Батарейки") ? "Батарея села! Нажми «Фонарь», чтобы заменить" : "Батарея села! Без света крысы осмелеют", 4.5f);
    }
    // ---- noise (stealth): movement + water + action spikes
    float mv = player.moveAmount;
    float base = mv * (player.running ? 1.0f : player.crouch ? 0.16f : 0.42f) + (sv.inWater ? mv * 0.35f : 0);
    if (hasPerk("silent")) base *= 0.6f;
    sv.noise = std::max(base, sv.noise - dt * 1.5f);
    // ---- sounds: footsteps, drips, heartbeat
    if (mv > 0.1f && !car.driving && !seated) {
        sv.stepT += dt * mv * (player.running ? 2.7f : player.crouch ? 1.2f : 1.9f);
        if (sv.stepT >= 1) {
            sv.stepT = 0;
            float vol = player.crouch ? 0.15f : player.running ? 0.6f : 0.35f;
            core::sfx::play(sv.inWater ? Id::StepWet : Id::Step, vol, 0.85f + rand01() * 0.3f);
        }
    }
    if (inShelter()) {
        sv.dripT -= dt;
        if (sv.dripT <= 0) { sv.dripT = 3 + rand01() * 7; core::sfx::play(Id::Drip, 0.15f + rand01() * 0.2f, 0.7f + rand01() * 0.6f); }
    }
    if (hp < 25) {
        sv.heartT -= dt;
        if (sv.heartT <= 0) { sv.heartT = 0.6f + hp / 40; core::sfx::play(Id::Heartbeat, 0.7f); }
    }
}

}  // namespace game
