// Drivable car (port of the original g16 driving model; no sound). Third-person camera.
#include "game/game.h"
#include <algorithm>
#include "game/zone_builder.h"
#include "models/models.h"
#include "raymath.h"
#include <cmath>

namespace game {

static void carRect(const CarState& c, Rect2& r) {
    float co = std::fabs(std::cos(c.ry)), si = std::fabs(std::sin(c.ry));
    float hx = co * 2.2f + si * 1.05f, hz = si * 2.2f + co * 1.05f;
    r = {c.pos.x - hx, c.pos.x + hx, c.pos.z - hz, c.pos.z + hz};
}

void Game::setupCar() {
    car = CarState();
    car.body = &models::cached("car:drive", [](models::MeshBuilder& mb) { models::carBody(mb, models::hex(0xb31a1a)); });
    car.wheel = &models::cached("car:wheel", [](models::MeshBuilder& mb) { models::wheel(mb); });
    Rect2 r;
    carRect(car, r);
    car.rect = world.addRect("out", r);
    car.act = world.addInteract("out", boxAt(car.pos.x, 0.95f, car.pos.z, 4.6f, 1.9f, 2.2f), "Машина (сесть)", [this]() { enterCar(); });
}

void Game::enterCar() {
    if (busy || dead || zone != "out" || car.driving) return;
    car.driving = true;
    busy = true;
    player.crouch = false;
    world.removeRect("out", car.rect);
    car.rect = 0;
    car.v = 0;
    car.steer = 0;
    car.camYaw = car.ry - PI / 2;
    msg("За рулём. W/S или джойстик — газ и тормоз, A/D — руль, Пробел — ручник. «Действие» — выйти", 6.5f);
}

void Game::exitCar() {
    if (!car.driving) return;
    if (std::fabs(car.v) > 4) return msg("Сначала остановись");
    float c = std::cos(car.ry), s = std::sin(car.ry);
    Vector2 L[3] = {{-s, -c}, {s, c}, {-c, s}};
    float ex = car.pos.x + L[0].x * 2.7f, ez = car.pos.z + L[0].y * 2.7f;
    for (auto& q : L) {
        float x = car.pos.x + q.x * 2.7f, z = car.pos.z + q.y * 2.7f;
        if (!world.blocked("out", x, z)) { ex = x; ez = z; break; }
    }
    car.driving = false;
    car.v = 0;
    Rect2 r;
    carRect(car, r);
    car.rect = world.addRect("out", r);
    if (Interactable* a = world.interact(car.act)) a->box = boxAt(car.pos.x, 0.95f, car.pos.z, 4.6f, 1.9f, 2.2f);
    player.fov = 70;
    player.place(ex, 0, ez, car.camYaw);
    busy = false;
}

void Game::updateCar(float dt, const PlayerInput& in) {
    if (!car.driving) return;
    float th = std::clamp(in.move.y, -1.0f, 1.0f);
    float st = std::clamp(-in.move.x, -1.0f, 1.0f);
    bool hb = IsKeyDown(KEY_SPACE);
    float v = car.v, acc = 0;
    if (th > 0.05f) acc = v < -0.3f ? 16 : 8.5f * th * (1 - std::max(0.0f, v) / 36);
    else if (th < -0.05f) acc = v > 0.3f ? -16 : -4 * (-th) * (1 - std::max(0.0f, -v) / 9);
    if (hb) acc -= (v > 0 ? 1 : v < 0 ? -1 : 0) * 20;
    v += acc * dt;
    v -= v * 0.18f * dt + (th != 0 ? 0 : (v > 0 ? 1 : v < 0 ? -1 : 0) * std::min(std::fabs(v), 2.2f * dt));
    if (hb && std::fabs(v) < 0.5f) v = 0;
    v = std::clamp(v, -9.0f, 34.0f);
    car.steer += (st * 0.6f / (1 + std::fabs(v) * 0.09f) - car.steer) * std::min(1.0f, dt * 8);
    float nry = car.ry + v / 2.8f * std::tan(car.steer) * dt;
    float nx = car.pos.x + std::cos(car.ry) * v * dt, nz = car.pos.z - std::sin(car.ry) * v * dt;
    auto free = [&](float x, float z, float a) {
        const float CP[8][2] = {{2.1f, 0}, {2.1f, .85f}, {2.1f, -.85f}, {-2.1f, .85f}, {-2.1f, -.85f}, {-2.1f, 0}, {0, .9f}, {0, -.9f}};
        float c = std::cos(a), s = std::sin(a);
        for (auto& p : CP) if (world.blocked("out", x + p[0] * c + p[1] * s, z - p[0] * s + p[1] * c, 0.05f)) return false;
        return true;
    };
    if (free(nx, nz, nry)) { car.pos.x = nx; car.pos.z = nz; car.ry = nry; }
    else if (free(nx, car.pos.z, car.ry)) { car.pos.x = nx; v *= 0.6f; }
    else if (free(car.pos.x, nz, car.ry)) { car.pos.z = nz; v *= 0.6f; }
    else v *= -0.25f;
    car.v = v;
    car.wheelRot -= v * dt / 0.38f;
    // chase camera
    float da = car.ry - PI / 2 - car.camYaw;
    da = std::atan2(std::sin(da), std::cos(da));
    car.camYaw += da * std::min(1.0f, dt * 5) + in.look.x * 0.3f;
    float d = 6.5f + std::min(2.0f, std::fabs(v) * 0.05f);
    player.yaw = car.camYaw;
    player.pitch = -0.2f;
    player.pos = {car.pos.x + std::sin(player.yaw) * d, 2.6f, car.pos.z + std::cos(player.yaw) * d};
    player.fov = 70 + std::min(14.0f, std::fabs(v) * 0.42f);
    player.running = false;
}

}  // namespace game
