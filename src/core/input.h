// core/input.h — unified pointer (multi-touch / mouse) + keyboard input.
//
// Per frame: call input::update() once, then UI code claims pointers with pressedIn()/tappedIn(),
// then gameplay reads touchControls() (left virtual stick + right-side drag look + tap) and
// keyboard/mouse helpers. On desktop the mouse is a pointer with id 0 unless the cursor is
// locked for mouse-look.
#pragma once
#include "raylib.h"
#include <vector>

namespace core::input {

enum class Owner { None = 0, UI, Stick, Look };

struct Pointer {
    int id = 0;
    Vector2 pos{}, start{}, prev{};
    double t0 = 0;
    bool pressed = false;    // went down this frame
    bool released = false;   // went up this frame (pos = last position)
    float travel = 0;        // accumulated movement in px
    Owner owner = Owner::None;
};

void update();
const std::vector<Pointer>& pointers();

// UI helpers. pressedIn claims the pointer so gameplay ignores it.
bool pressedIn(Rectangle r);
bool tappedIn(Rectangle r);                 // released inside r, after being pressed inside r
bool downIn(Rectangle r);                   // any pointer currently held inside r
bool anyReleased();
bool anyPressed();

struct TouchState {
    Vector2 move{};          // virtual stick, x right, y forward, length <= 1
    Vector2 look{};          // look delta in pixels this frame
    bool tap = false;        // short tap on the look side (= "use")
    bool stickActive = false;
    Vector2 stickCenter{}, stickKnob{};
    float stickRadius = 50;
};
// Assigns unclaimed pointers: left part of the screen -> stick, rest -> look.
const TouchState& touchControls(float leftFraction = 0.45f);

// Desktop mouse look
void setCursorLocked(bool locked);
bool cursorLocked();
Vector2 mouseDelta();

}  // namespace core::input
