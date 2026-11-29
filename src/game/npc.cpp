// NPCs: pedestrians, grannies on benches (food quest), police patrol, clerks turning to the
// player, and the rare other digger in a shelter (friendly or hostile).
#include "game/game.h"
#include "game/items.h"
#include "game/zone_builder.h"
#include "models/models.h"
#include <algorithm>
#include <cmath>

namespace game {
using models::hex;

static std::shared_ptr<models::PersonModel> mkPerson(const models::PersonStyle& st) {
    return std::make_shared<models::PersonModel>(models::buildPerson(st));
}

void Game::spawnCityPeople() {
    const unsigned cols[4] = {0x8a3a3a, 0x3a5a8a, 0x5a7a3a, 0x7a6a2a};
    for (int i = 0; i < 8; i++) {
        Walker w;
        models::PersonStyle st;
        st.shirt = hex(cols[i % 4]);
        st.female = i % 3 == 0;
        w.model = mkPerson(st);
        w.z = i % 2 ? 6.5f : -6.5f;
        w.x = -150 + rand01() * 100 + i * 30;
        w.dir = rand01() < 0.5f ? 1 : -1;
        w.speed = 0.9f + rand01() * 0.8f;
        w.phase = rand01() * 6;
        walkers.push_back(w);
    }
    // grannies on the benches in front of the entrances (20% chance each, at least one)
    std::vector<std::pair<float, float>> benches;
    for (float x : {-120.f, -95.f, -70.f, -45.f, -20.f, 5.f, 30.f, 55.f, 80.f, 105.f}) benches.push_back({x + 5, -32 + 8.5f});
    for (float x : {-110.f, -60.f, -10.f, 40.f, 90.f}) benches.push_back({x + 5, -70 + 8.5f});
    for (float x : {-100.f, -50.f, 0.f, 50.f, 100.f}) benches.push_back({x + 5, 70 + 8.5f});
    bool any = false;
    for (size_t i = 0; i < benches.size(); i++) {
        bool forced = !any && benches[i].first == -15;   // the bench by the player's entrance
        if (!(rand01() < 0.2f || forced)) continue;
        any = true;
        models::PersonStyle st;
        st.granny = true;
        st.sitting = true;
        st.shirt = hex(i % 2 ? 0x7a3b6a : 0x5a6a3a);
        StaticPerson p;
        p.model = mkPerson(st);
        p.zone = "out";
        p.pos = {benches[i].first, 0, benches[i].second - 0.05f};
        p.ry0 = p.ry = 0;
        people.push_back(p);
        world.addInteract("out", boxAt(p.pos.x, 0.8f, p.pos.z + 0.1f, 0.7f, 1.6f, 0.8f), "Бабушка", [this]() { grannyTalk(); });
    }
    models::PersonStyle cs;
    cs.cop = true;
    cs.shirt = hex(0x1f3a6a);
    cop = Cop();
    cop.model = mkPerson(cs);
}

void Game::grannyTalk() {
    if (!granny.active) {
        std::vector<std::string> ks = items::foodNames();
        std::shuffle(ks.begin(), ks.end(), rng);
        ks.resize(2 + randInt(0, 1));
        int r = 50 + randInt(0, 50);
        for (auto& k : ks) r += items::foods().at(k).price;
        granny = {true, ks, r};
        std::string list;
        for (size_t i = 0; i < ks.size(); i++) list += (i ? ", " : "") + ks[i];
        grannyQuestText = "Квест: " + list + " → " + std::to_string(r) + " грн";
        return msg("«О, внучок, привет… я уже такая старенькая. Купи мне, пожалуйста: " + list + ". За это дам " + std::to_string(r) + " грн»", 7.5f);
    }
    std::string list;
    bool all = true;
    for (size_t i = 0; i < granny.wants.size(); i++) {
        list += (i ? ", " : "") + granny.wants[i];
        if (!inv.has(granny.wants[i])) all = false;
    }
    if (!all) return msg("«Внучок, ты принёс: " + list + "?»", 4.5f);
    for (auto& k : granny.wants) inv.remove(k);
    money += granny.reward;
    msg("«Спасибо, внучок!» Получено " + std::to_string(granny.reward) + " грн");
    granny = GrannyQuest();
    grannyQuestText.clear();
    save();
}

void Game::spawnDigger(Shelter& S) {
    killDigger();
    digger.present = true;
    digger.hostile = rand01() < 0.5f;
    digger.gave = false;
    digger.zone = S.zone;
    digger.pos = {S.x + 8, -50, S.z + 3};
    models::PersonStyle st;
    st.digger = true;
    st.shirt = hex(0x4a5a3a);
    digger.model = mkPerson(st);
    digger.hp = 4;
    digger.act = world.addInteract(S.zone, boxAt(digger.pos.x, -49.1f, digger.pos.z, 0.7f, 1.8f, 0.6f), "Другой диггер", [this]() {
        if (digger.hostile) return hitDigger();
        if (digger.gave) return msg("Диггер: «Удачи внизу, братан!»");
        digger.gave = true;
        std::string it = rand01() < 0.5f ? "Аптечка" : "Фильтр";
        inv.add(it);
        addXp(10, "Знакомство");
        msg("Диггер: «Привет! Давай держаться вместе. Держи: " + it + "»");
    });
    msg(digger.hostile ? "В темноте слышны чужие шаги…" : "В темноте кто-то стоит. Присмотрись.");
}

void Game::killDigger() {
    if (digger.act >= 0) world.removeInteract(digger.act);
    if (digger.model) digger.model->unload();
    digger = DiggerNpc();
}

void Game::updateNpcs(float dt) {
    for (auto& w : walkers) {
        w.x += w.dir * w.speed * dt;
        if (w.x > w.b || w.x < w.a) w.dir = -w.dir;
        w.phase += dt * w.speed * 5;
    }
    // clerks turn towards the player
    for (auto& c : people) {
        if (c.wave > 0) c.wave -= dt;
        float ty = c.ry0;
        if (c.clerk && c.zone == zone) {
            float dx = player.pos.x - c.pos.x, dz = player.pos.z - c.pos.z;
            if (std::hypot(dx, dz) < 9) {
                float e = std::atan2(dx, dz) - c.ry0;
                e = std::atan2(std::sin(e), std::cos(e));
                ty = c.ry0 + std::clamp(e, -1.0f, 1.0f);
            }
        }
        float e2 = ty - c.ry;
        c.ry += std::atan2(std::sin(e2), std::cos(e2)) * std::min(1.0f, dt * 4);
    }
    // police patrol along the street
    if (cop.on) {
        cop.x += cop.dir * 1.6f * dt;
        if (std::fabs(cop.x) > 168) { cop.on = false; cop.t = 40 + rand01() * 60; }
    } else if ((cop.t -= dt) <= 0) {
        cop.on = true;
        cop.dir = rand01() < 0.5f ? 1 : -1;
        cop.x = -cop.dir * 165.0f;
        cop.z = rand01() < 0.5f ? -6.5f : 6.5f;
        if (zone == "out" && started) msg("По улице ходит полицейский. Не лазь в убежище при нём!", 4);
    }
    // hostile digger: notices the player by noise or sight, loses a crouching player in the dark
    if (digger.present && digger.hostile && zone == digger.zone && !busy && !dead) {
        float dx = player.pos.x - digger.pos.x, dz = player.pos.z - digger.pos.z, d = std::hypot(dx, dz);
        digger.cooldown -= dt;
        bool seen = d < (lightWorks() || curZone().lit ? 12.0f : 5.0f) || d < sv.noise * 18;
        if (!digger.aware && seen) { digger.aware = true; msg("Диггер заметил тебя!"); }
        if (digger.aware && player.crouch && !lightWorks() && !curZone().lit && d > 6 && sv.noise < 0.2f) {
            digger.aware = false;
            msg("Диггер потерял тебя в темноте");
        }
        if (digger.aware && d < 18 && d > 0.9f && digger.cooldown < 0.8f) {
            digger.walk += dt * 8;
            float nx = digger.pos.x + dx / d * 3.4f * dt, nz = digger.pos.z + dz / d * 3.4f * dt;
            if (!world.blocked(zone, nx, digger.pos.z)) digger.pos.x = nx;
            if (!world.blocked(zone, digger.pos.x, nz)) digger.pos.z = nz;
            if (Interactable* a = world.interact(digger.act)) a->box = boxAt(digger.pos.x, -49.1f, digger.pos.z, 0.7f, 1.8f, 0.6f);
        }
        if (d < 1.4f && digger.cooldown <= 0) {
            digger.cooldown = 1.2f;
            msg("Диггер ударил тебя ножом!");
            damage(22, "Другой диггер зарезал тебя ножом.", true);
        }
    }
}

}  // namespace game
