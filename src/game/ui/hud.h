// game/ui/hud.h — in-game HUD: stats, hint, messages, objective, compass, touch buttons.
#pragma once

namespace game {
class Game;
}

namespace game::ui {

struct HudActions {
    bool action = false, crouch = false, jump = false, runToggle = false, inventory = false, pause = false;
    bool journal = false, light = false, mask = false, heal = false;
};

class Hud {
public:
    HudActions draw(Game& g);
    // claim new touches that land on HUD buttons (call before gameplay reads touch input)
    void claim(Game& g);
    bool runLatched = false;   // touch "Бег" toggle (original RN)
};

}  // namespace game::ui
