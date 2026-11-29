// game/player.h — first-person body: movement with 2D collision, crouch, jump, camera.
#pragma once
#include "raylib.h"
#include <string>

namespace game {

class World;

struct PlayerInput {
    Vector2 move{};        // x = strafe right, y = forward (-1..1)
    Vector2 look{};        // radians: x = yaw delta (+ = turn left), y = pitch delta (+ = up)
    bool run = false;
    bool jump = false;
};

struct Player {
    Vector3 pos{100, 301.7f, 2.5f};   // eye position
    float yaw = 0, pitch = 0;
    float eye = 1.7f;                  // current eye height above floor (crouch lerps to 0.9)
    bool crouch = false;
    float jumpY = 0, jumpV = 0;
    float moveAmount = 0;              // 0..1, for head bob / hand sway
    bool running = false;              // actually moving fast this frame
    float fov = 70;
    float speedMul = 1;                // hazards (flooded rooms) slow the player down
    float bobPhase = 0;                // head bob (camera only; picking uses the unbobbed eye)
    float bobAmp = 0;
    Vector3 shake{};                   // camera shake offset (set by the game each frame)

    Vector3 forward() const;           // view direction
    Vector3 flatForward() const;       // horizontal
    Camera3D camera() const;
    Ray viewRay() const;
    void lookAt(Vector3 target);       // sets yaw/pitch to look at a point
    void place(float x, float floorY, float z, float yawRad);

    // Moves the player. `frozen` = UI open / transitions (no movement, gravity still settles).
    void update(float dt, const PlayerInput& in, const World& w, const std::string& zone, bool frozen);
    void toggleCrouch() { crouch = !crouch; }
    void jump();
};

}  // namespace game
