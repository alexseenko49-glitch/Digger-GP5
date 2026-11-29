// Scene submission: current zone's static mesh, props, people, car, held item.
#include "game/game.h"
#include "game/items.h"
#include "game/placeholders.h"
#include "gfx/renderer.h"
#include "models/models.h"
#include "raymath.h"
#include <cmath>

namespace game {

void Game::drawPerson(const models::PersonModel& pm, Vector3 pos, float ry, float phase, float armWave) {
    auto& r = gfx::renderer();
    Matrix base = MatrixMultiply(MatrixRotateY(ry), MatrixTranslate(pos.x, pos.y, pos.z));
    float a = std::sin(phase) * 0.7f;
    r.draw(pm.body, base);
    if (pm.hasLegs) {
        r.draw(pm.legL, MatrixMultiply(MatrixMultiply(MatrixRotateX(a), MatrixTranslate(pm.hipL.x, pm.hipL.y, pm.hipL.z)), base));
        r.draw(pm.legR, MatrixMultiply(MatrixMultiply(MatrixRotateX(-a), MatrixTranslate(pm.hipR.x, pm.hipR.y, pm.hipR.z)), base));
        Matrix armL = MatrixMultiply(MatrixMultiply(MatrixRotateZ(-0.08f), MatrixRotateX(-a * 0.8f)), MatrixTranslate(pm.shoulderL.x, pm.shoulderL.y, pm.shoulderL.z));
        Matrix armR = MatrixMultiply(MatrixMultiply(MatrixRotateZ(0.08f + armWave), MatrixRotateX(a * 0.8f)), MatrixTranslate(pm.shoulderR.x, pm.shoulderR.y, pm.shoulderR.z));
        r.draw(pm.armL, MatrixMultiply(armL, base));
        r.draw(pm.armR, MatrixMultiply(armR, base));
    }
}

void Game::drawHand() {
    if (hand.empty() || car.driving || seated) return;
    const gfx::MeshSet* ms = gameItemModel(hand);
    if (!ms) return;
    Vector3 f = player.forward();
    Vector3 right = Vector3Normalize(Vector3CrossProduct(f, {0, 1, 0}));
    Vector3 up = Vector3CrossProduct(right, f);
    Vector3 back = Vector3Negate(f);
    Vector3 p = player.camera().position;
    Matrix cam = {right.x, up.x, back.x, p.x, right.y, up.y, back.y, p.y, right.z, up.z, back.z, p.z, 0, 0, 0, 1};
    float mv = player.moveAmount;
    float ph = gameTime * (5 + mv * 3.5f);
    Vector3 off = {0.24f + std::sin(ph * 0.5f) * (0.004f + 0.014f * mv), -0.24f + std::sin(ph) * (0.004f + 0.016f * mv), -0.5f};
    Matrix local;
    if (items::isMask(hand)) local = MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -0.45f, 0), MatrixScale(0.6f, 0.6f, 0.6f)), MatrixRotateY(0.4f));
    else if (hand == "Фонарик") local = MatrixMultiply(MatrixTranslate(0, -0.05f, 0), MatrixRotateY(0.05f));
    else if (hand == "Лом" || hand == "Молоток") local = MatrixMultiply(MatrixRotateZ(PI / 2), MatrixRotateX(-0.3f));
    else if (hand == "Гаечный ключ") local = MatrixMultiply(MatrixRotateX(-1.2f), MatrixRotateY(0.5f));
    else local = MatrixMultiply(MatrixTranslate(0, -0.1f, 0), MatrixRotateY(0.5f));
    local = MatrixMultiply(local, MatrixRotateZ(std::sin(ph * 0.5f) * (0.012f + 0.04f * mv)));
    if (swingT > 0) {   // melee swing: chop down and forward
        float k = swingT / 0.35f, arc = std::sin(k * PI);
        local = MatrixMultiply(local, MatrixRotateX(-arc * 1.1f));
        off.z -= arc * 0.18f;
        off.y += arc * 0.06f;
        off.x -= arc * 0.08f;
    }
    local = MatrixMultiply(local, MatrixTranslate(off.x, off.y, off.z));
    gfx::renderer().draw(*ms, MatrixMultiply(local, cam));
}

void Game::drawWorld() {
    auto& r = gfx::renderer();
    bool menuView = screen == Screen::Menu;
    std::string keepZone = zone;
    if (menuView) zone = "out";
    Camera3D cam = player.camera();
    if (menuView) {
        float t = gameTime * 0.04f;
        cam.position = {std::cos(t) * 95, 55, std::sin(t) * 95 - 5};
        cam.target = {0, 0, -5};
        cam.up = {0, 1, 0};
        cam.fovy = 55;
    }
    gfx::LightEnv env = buildLightEnv();
    r.beginScene(cam, env, gameTime);
    if (Zone* z = world.zone(zone)) r.draw(z->mesh, MatrixIdentity());
    for (auto& p : world.props())
        if (p.visible && p.zone == zone && p.mesh) r.draw(*p.mesh, p.xf, p.tint);
    for (auto& c : people)
        if (c.zone == zone && c.model) drawPerson(*c.model, c.pos, c.ry, 0, c.wave > 0 ? 2.4f + std::sin(gameTime * 11) * 0.3f : 0);
    if (zone == "out") {
        for (auto& w : walkers) drawPerson(*w.model, {w.x, 0.1f + std::fabs(std::sin(w.phase)) * 0.04f, w.z}, w.dir > 0 ? PI / 2 : -PI / 2, w.phase, 0);
        if (cop.on && cop.model) drawPerson(*cop.model, {cop.x, 0.1f, cop.z}, cop.dir > 0 ? PI / 2 : -PI / 2, gameTime * 8, 0);
        if (car.body) {
            Matrix base = MatrixMultiply(MatrixRotateY(car.ry), MatrixTranslate(car.pos.x, car.pos.y, car.pos.z));
            r.draw(*car.body, base);
            for (int i = 0; i < 4; i++) {
                float x = i < 2 ? 1.4f : -1.4f, zz = (i % 2) ? -0.88f : 0.88f;
                Matrix w = MatrixMultiply(MatrixRotateZ(car.wheelRot), MatrixMultiply(i < 2 ? MatrixRotateY(car.steer) : MatrixIdentity(), MatrixTranslate(x, 0.38f, zz)));
                r.draw(*car.wheel, MatrixMultiply(w, base));
            }
        }
    }
    if (digger.present && digger.zone == zone && digger.model) {
        float ry = std::atan2(player.pos.x - digger.pos.x, player.pos.z - digger.pos.z);
        drawPerson(*digger.model, digger.pos, ry, digger.hostile ? digger.walk : 0, digger.hostile && digger.cooldown > 0.9f ? 1.6f : 0);
    }
    // rats (placeholder mesh until the Models agent adds one)
    if (inShelter())
        for (auto& rt : rats) {
            if (rt.state == RatState::Dead && rt.deadT > 25) continue;
            float sc = rt.big ? 1.6f : 1.0f;
            float bob = rt.state == RatState::Dead ? 0 : std::fabs(std::sin(rt.anim)) * 0.03f;
            Matrix m = MatrixMultiply(MatrixScale(sc, sc, sc), MatrixRotateY(rt.yaw));
            if (rt.state == RatState::Dead) m = MatrixMultiply(MatrixRotateZ(PI / 2), m);
            m = MatrixMultiply(m, MatrixTranslate(rt.pos.x, rt.pos.y + bob + (rt.state == RatState::Dead ? 0.1f * sc : 0), rt.pos.z));
            r.draw(ratMesh(rt.big), m);
        }
    if (!menuView) drawHand();
    r.endScene();
    zone = keepZone;
}

}  // namespace game
