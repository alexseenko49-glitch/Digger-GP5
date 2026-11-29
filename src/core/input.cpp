#include "core/input.h"
#include "core/platform.h"
#include "raymath.h"
#include <cmath>

namespace core::input {

static std::vector<Pointer> g_ptrs;     // includes pointers released this frame
static TouchState g_touch;
static bool g_locked = false;
static int g_stickId = -1;

static Pointer* find(int id) {
    for (auto& p : g_ptrs) if (p.id == id) return &p;
    return nullptr;
}

void update() {
    // drop pointers released last frame
    for (size_t i = 0; i < g_ptrs.size();) {
        if (g_ptrs[i].released) g_ptrs.erase(g_ptrs.begin() + i); else i++;
    }
    for (auto& p : g_ptrs) { p.pressed = false; p.prev = p.pos; }

    std::vector<int> live;
    std::vector<Vector2> livePos;
    bool useTouch = kAndroid || GetTouchPointCount() > 0;
    if (useTouch) {
        int n = GetTouchPointCount();
        for (int i = 0; i < n; i++) { live.push_back(GetTouchPointId(i)); livePos.push_back(GetTouchPosition(i)); }
    } else if (!g_locked && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        live.push_back(0);
        livePos.push_back(GetMousePosition());
    }
    for (size_t i = 0; i < live.size(); i++) {
        Pointer* p = find(live[i]);
        if (!p) {
            Pointer np;
            np.id = live[i];
            np.pos = np.start = np.prev = livePos[i];
            np.t0 = GetTime();
            np.pressed = true;
            g_ptrs.push_back(np);
        } else {
            p->pos = livePos[i];
            p->travel += fabsf(p->pos.x - p->prev.x) + fabsf(p->pos.y - p->prev.y);
        }
    }
    for (auto& p : g_ptrs) {
        bool alive = false;
        for (int id : live) if (id == p.id) alive = true;
        if (!alive) p.released = true;
    }
}

const std::vector<Pointer>& pointers() { return g_ptrs; }

bool pressedIn(Rectangle r) {
    for (auto& p : g_ptrs)
        if (p.pressed && p.owner == Owner::None && CheckCollisionPointRec(p.start, r)) { p.owner = Owner::UI; return true; }
    return false;
}
bool tappedIn(Rectangle r) {
    for (auto& p : g_ptrs)
        if (p.released && (p.owner == Owner::None || p.owner == Owner::UI) && CheckCollisionPointRec(p.start, r) &&
            CheckCollisionPointRec(p.pos, r) && p.travel < 30) {
            p.owner = Owner::UI;
            return true;
        }
    return false;
}
bool downIn(Rectangle r) {
    for (auto& p : g_ptrs) if (!p.released && CheckCollisionPointRec(p.pos, r)) return true;
    return false;
}
bool anyReleased() { for (auto& p : g_ptrs) if (p.released) return true; return false; }
bool anyPressed() { for (auto& p : g_ptrs) if (p.pressed) return true; return false; }

const TouchState& touchControls(float leftFraction) {
    g_touch.look = {0, 0};
    g_touch.tap = false;
    float sw = (float)GetScreenWidth();
    g_touch.stickRadius = 55 * uiScale();
    for (auto& p : g_ptrs) {
        if (p.pressed && p.owner == Owner::None) {
            if (p.start.x < sw * leftFraction && g_stickId < 0) { p.owner = Owner::Stick; g_stickId = p.id; }
            else p.owner = Owner::Look;
        }
        if (p.owner == Owner::Look) {
            g_touch.look.x += p.pos.x - p.prev.x;
            g_touch.look.y += p.pos.y - p.prev.y;
            if (p.released && p.travel < 12 && GetTime() - p.t0 < 0.3) g_touch.tap = true;
        }
    }
    Pointer* s = g_stickId >= 0 ? find(g_stickId) : nullptr;
    if (s && !s->released) {
        Vector2 d = Vector2Subtract(s->pos, s->start);
        float R = g_touch.stickRadius;
        float len = Vector2Length(d) / R;
        Vector2 n = len > 1 ? Vector2Scale(d, 1.0f / (len * R)) : Vector2Scale(d, 1.0f / R);
        g_touch.move = {n.x, -n.y};
        g_touch.stickActive = true;
        g_touch.stickCenter = s->start;
        g_touch.stickKnob = Vector2Add(s->start, Vector2Scale(n, R * 0.6f));
    } else {
        g_stickId = -1;
        g_touch.move = {0, 0};
        g_touch.stickActive = false;
    }
    return g_touch;
}

void setCursorLocked(bool locked) {
    if (kAndroid || locked == g_locked) return;
    g_locked = locked;
    if (locked) DisableCursor(); else EnableCursor();
}
bool cursorLocked() { return g_locked; }
Vector2 mouseDelta() { return g_locked ? GetMouseDelta() : Vector2{0, 0}; }

}  // namespace core::input
