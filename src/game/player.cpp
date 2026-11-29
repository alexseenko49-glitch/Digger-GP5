#include "game/player.h"
#include "game/world.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace game {

Vector3 Player::forward() const {
    return {-sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)};
}
Vector3 Player::flatForward() const { return {-sinf(yaw), 0, -cosf(yaw)}; }

Camera3D Player::camera() const {
    Camera3D c{};
    // head bob: vertical bounce + slight side sway, scaled by how fast we move
    Vector3 f = flatForward();
    Vector3 right = {-f.z, 0, f.x};
    float by = sinf(bobPhase * 2) * 0.045f * bobAmp, bx = sinf(bobPhase) * 0.03f * bobAmp;
    Vector3 p = {pos.x + right.x * bx + shake.x, pos.y + by + shake.y, pos.z + right.z * bx + shake.z};
    c.position = p;
    c.target = Vector3Add(Vector3Add(p, forward()), {shake.x * 2, shake.y * 2, shake.z * 2});
    c.up = {0, 1, 0};
    c.fovy = fov;
    c.projection = CAMERA_PERSPECTIVE;
    return c;
}

Ray Player::viewRay() const { return Ray{pos, forward()}; }

void Player::lookAt(Vector3 t) {
    Vector3 d = Vector3Subtract(t, pos);
    yaw = atan2f(-d.x, -d.z);
    pitch = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z));
}

void Player::place(float x, float floorY, float z, float yawRad) {
    eye = 1.7f;
    crouch = false;
    jumpY = jumpV = 0;
    pos = {x, floorY + eye, z};
    yaw = yawRad;
    pitch = 0;
}

void Player::jump() {
    if (jumpY > 0 || crouch) return;
    jumpV = 5.4f;
    jumpY = 0.001f;
}

void Player::update(float dt, const PlayerInput& in, const World& w, const std::string& zoneId, bool frozen) {
    const Zone* z = w.zone(zoneId);
    if (!z) return;
    moveAmount = 0;
    running = false;
    if (!frozen) {
        yaw += in.look.x;
        pitch = std::clamp(pitch + in.look.y, -1.4f, 1.4f);
        float f = std::clamp(in.move.y, -1.0f, 1.0f), s = std::clamp(in.move.x, -1.0f, 1.0f);
        bool fast = in.run && !crouch;
        float v = (crouch ? 2.0f : fast ? 7.0f : 4.2f) * speedMul * dt;
        float nx = pos.x + (-sinf(yaw) * f + cosf(yaw) * s) * v;
        float nz = pos.z + (-cosf(yaw) * f - sinf(yaw) * s) * v;
        moveAmount = std::min(1.0f, sqrtf(f * f + s * s));
        running = moveAmount > 0.1f && fast;
        if (!w.blocked(zoneId, nx, pos.z)) pos.x = nx;
        if (!w.blocked(zoneId, pos.x, nz)) pos.z = nz;
        if (in.jump) jump();
    }
    bobAmp += ((jumpY > 0 ? 0.0f : moveAmount * (running ? 1.4f : crouch ? 0.5f : 1.0f)) - bobAmp) * std::min(1.0f, dt * 8);
    bobPhase += dt * (running ? 6.5f : crouch ? 3.2f : 4.8f) * std::max(moveAmount, 0.0f) * (speedMul < 1 ? 0.7f : 1.0f);
    if (jumpV != 0 || jumpY > 0) {
        jumpV -= 16 * dt;
        jumpY = std::max(0.0f, jumpY + jumpV * dt);
        if (jumpY <= 0) { jumpY = 0; jumpV = 0; }
    }
    eye += ((crouch ? 0.9f : 1.7f) - eye) * std::min(1.0f, dt * 10);
    float floor = z->y + (z->heightFn ? z->heightFn(pos.x, pos.z) : 0.0f);
    pos.y = floor + eye + jumpY;
}

}  // namespace game
