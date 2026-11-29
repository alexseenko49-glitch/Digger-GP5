// Creatures in shelters: rats with a small, readable state machine, and melee combat.
//
// Rats hear noise (running > walking > crouching; water splashes), see the player up close,
// chase and bite (can cause bleeding). The flashlight beam scares ordinary rats away (fair
// counterplay); the rare «крысиный король» is tougher and ignores light. A crowbar, hammer or
// wrench in hand lets «Действие» hit the rat (or the hostile digger) in front of you.
#include "game/game.h"
#include "game/items.h"
#include "game/zone_builder.h"
#include "core/sfx.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace game {

static constexpr float UY = -50;
using core::sfx::Id;

static BoundingBox ratBox(const Rat& r) {
    float s = r.big ? 1.6f : 1.0f;
    return boxAt(r.pos.x, UY + 0.15f * s, r.pos.z, 0.6f * s, 0.45f * s, 0.6f * s);
}

void Game::clearRats() {
    for (auto& r : rats)
        if (r.act >= 0) world.removeInteract(r.act);
    rats.clear();
}

void Game::spawnRats(Shelter& S) {
    clearRats();
    static const int kCount[5] = {1, 3, 4, 6, 8};
    int n = kCount[std::clamp(S.tier, 0, 4)];
    if (S.rooms.empty()) return;
    for (int i = 0; i < n; i++) {
        for (int tries = 0; tries < 30; tries++) {
            const ShelterRoom& R = S.rooms[randInt(0, (int)S.rooms.size() - 1)];
            float x = R.x0 + 1 + rand01() * (R.x1 - R.x0 - 2), z = R.z0 + 1 + rand01() * (R.z1 - R.z0 - 2);
            if (world.blocked(S.zone, x, z, 0.3f)) continue;
            if (std::hypot(x - S.x, z - S.z - 1.5f) < 10) continue;   // not right at the ladder
            Rat r;
            r.pos = r.home = r.target = {x, UY, z};
            r.yaw = rand01() * 6.28f;
            r.big = S.tier >= 3 && rand01() < 0.2f;
            r.hp = r.big ? 5 : 2;
            r.t = rand01() * 3;
            int idx = (int)rats.size();
            r.act = world.addInteract(S.zone, ratBox(r), r.big ? "Крысиный король" : "Крыса", [this, idx]() { hitRat(idx); });
            rats.push_back(r);
            break;
        }
    }
}

float Game::meleeDamage() const {
    if (hand == "Лом" && cond("Лом") < 3) return 2;
    if (hand == "Молоток" && cond("Молоток") < 3) return 1.5f;
    if (hand == "Гаечный ключ" && cond("Гаечный ключ") < 3) return 1;
    return 0;
}

void Game::hitRat(int i) {
    if (i < 0 || i >= (int)rats.size()) return;
    Rat& r = rats[i];
    if (r.state == RatState::Dead) return;
    float d = std::hypot(r.pos.x - player.pos.x, r.pos.z - player.pos.z);
    if (d > 2.4f) return msg("Слишком далеко — подойди ближе");
    if (swingT > 0) return;
    float dmg = meleeDamage();
    swingT = 0.35f;
    sv.noise = std::max(sv.noise, 0.6f);
    if (dmg <= 0) {
        // a kick scares an ordinary rat for a moment, but does no harm
        if (!r.big) { r.state = RatState::Flee; r.t = 2.5f; }
        core::sfx::play(Id::Squeak, 0.6f, 1.2f);
        return msg("Пинок! Голыми руками крысу не взять — возьми в руку лом, молоток или ключ");
    }
    r.hp -= (int)std::ceil(dmg);
    core::sfx::play(Id::Hit, 0.8f, 0.9f + rand01() * 0.2f);
    fx.shake = std::max(fx.shake, 0.08f);
    wearItem(hand, 0.03f);
    if (r.hp > 0) {
        r.state = r.big ? RatState::Chase : RatState::Flee;
        r.t = 1.5f;
        core::sfx::play(Id::Squeak, 0.8f, 1.3f);
        return;
    }
    r.state = RatState::Dead;
    r.deadT = 0;
    if (r.act >= 0) { world.removeInteract(r.act); r.act = -1; }
    stat("rats");
    contractEvent(ContractKind::Rats);
    addXp(r.big ? 30 : 8, r.big ? "Крысиный король" : "Крыса");
    if (r.big) {
        std::string a = items::rollArtifact(rand01(), 3, 1.5f);
        if (!inv.isFull()) { addItem(a); msg("У крысиного короля в гнезде: " + a); }
    }
}

void Game::hitDigger() {
    if (!digger.present || !digger.hostile) return;
    float d = std::hypot(digger.pos.x - player.pos.x, digger.pos.z - player.pos.z);
    if (d > 2.6f) return msg("Слишком далеко — подойди ближе");
    if (swingT > 0) return;
    float dmg = meleeDamage();
    if (dmg <= 0) return msg("Диггер молча поворачивается. В руке блеснул нож!");
    swingT = 0.35f;
    digger.hp -= dmg;
    digger.cooldown = std::max(digger.cooldown, 0.6f);   // staggered
    core::sfx::play(Id::Hit, 0.9f, 0.8f);
    fx.shake = std::max(fx.shake, 0.12f);
    wearItem(hand, 0.06f);
    if (digger.hp > 0) return msg("Попал! Диггер шатается");
    // defeated: he drops his loot and runs off
    std::string a = items::rollArtifact(rand01(), 4, 1.6f);
    if (!inv.isFull()) addItem(a);
    money += 40 + randInt(0, 60);
    core::sfx::play(Id::Coin, 0.7f);
    stat("diggers");
    addXp(50, "Диггер");
    msg("Диггер бросил рюкзак и сбежал по лестнице! Тебе достались деньги" + std::string(inv.isFull() ? "" : " и " + a));
    killDigger();
}

void Game::updateCreatures(float dt) {
    if (swingT > 0) swingT -= dt;
    Shelter* S = inShelter() ? curShelter() : nullptr;
    if (!S || rats.empty()) return;
    bool frozen = busy || dead;
    Vector3 fwd = player.forward();
    bool light = lightWorks() && !curZone().lit;
    float hearR = sv.noise * 16;
    for (auto& r : rats) {
        if (r.state == RatState::Dead) {
            r.deadT += dt;
            continue;
        }
        if (frozen) continue;
        float dx = player.pos.x - r.pos.x, dz = player.pos.z - r.pos.z, d = std::hypot(dx, dz);
        // in the flashlight beam?
        Vector3 to = Vector3Normalize({r.pos.x - player.pos.x, UY + 0.1f - player.pos.y, r.pos.z - player.pos.z});
        bool lit = light && d < 10 && Vector3DotProduct(to, fwd) > 0.86f;
        r.t -= dt;
        r.cooldown -= dt;
        r.squeak -= dt;
        float speed = 0;
        Vector3 goal = r.pos;
        switch (r.state) {
            case RatState::Idle:
                if (r.t <= 0) {
                    r.t = 2 + rand01() * 3;
                    r.target = {r.home.x + (rand01() - 0.5f) * 5, UY, r.home.z + (rand01() - 0.5f) * 5};
                }
                goal = r.target;
                speed = 0.7f;
                if (d < hearR) { r.state = RatState::Alert; r.target = player.pos; r.t = 4; }
                if (d < (lit ? 3.0f : 4.5f)) { r.state = RatState::Chase; r.t = 0; }
                break;
            case RatState::Alert:
                goal = r.target;
                speed = 2.2f;
                if (d < hearR) r.target = player.pos;
                if (d < 5) r.state = RatState::Chase;
                if (r.t <= 0) { r.state = RatState::Idle; r.home = r.pos; }
                break;
            case RatState::Chase:
                goal = player.pos;
                speed = r.big ? 2.9f : 3.6f;
                if (d > 15) { r.state = RatState::Alert; r.target = player.pos; r.t = 4; }
                if (lit && !r.big) { r.state = RatState::Flee; r.t = 2.5f; }
                if (d < 0.85f) speed = 0;
                if (d < 0.95f && r.cooldown <= 0) {
                    r.cooldown = 1.3f;
                    damage(r.big ? 11 : 5, "Крысы загрызли тебя в темноте.", true);
                    core::sfx::play(Id::Squeak, 0.9f, 0.9f);
                }
                break;
            case RatState::Flee:
                goal = {r.pos.x - dx, UY, r.pos.z - dz};
                speed = 4.0f;
                if (r.t <= 0) { r.state = RatState::Idle; r.home = r.pos; r.t = 1; }
                break;
            case RatState::Dead: break;
        }
        if (r.squeak <= 0 && d < 12 && (r.state == RatState::Chase || r.state == RatState::Flee)) {
            r.squeak = 1.2f + rand01() * 2;
            core::sfx::play(Id::Squeak, std::clamp(1 - d / 12, 0.1f, 0.8f), 0.9f + rand01() * 0.3f);
            showTip(4, "Крысы! Они слышат шум (бег громче всего) и боятся луча фонаря. С ломом, молотком или ключом в руке — бей «Действием».");
        }
        if (speed > 0) {
            float gx = goal.x - r.pos.x, gz = goal.z - r.pos.z, gl = std::hypot(gx, gz);
            if (gl > 0.05f) {
                float step = std::min(gl, speed * dt);
                float nx = r.pos.x + gx / gl * step, nz = r.pos.z + gz / gl * step;
                bool moved = false;
                if (!world.blocked(zone, nx, r.pos.z, 0.15f)) { r.pos.x = nx; moved = true; }
                if (!world.blocked(zone, r.pos.x, nz, 0.15f)) { r.pos.z = nz; moved = true; }
                if (!moved && r.state == RatState::Idle) r.t = 0;   // pick another wander target
                float ty = std::atan2(gx, gz);
                float e = std::atan2(std::sin(ty - r.yaw), std::cos(ty - r.yaw));
                r.yaw += e * std::min(1.0f, dt * 10);
                r.anim += dt * speed * 8;
            }
        }
        if (Interactable* a = world.interact(r.act)) a->box = ratBox(r);
    }
}

}  // namespace game
