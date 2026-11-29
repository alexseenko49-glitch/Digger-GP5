// game/ui/menu.h — main menu, "how to play", pause menu, settings, game-over screen.
#pragma once
#include <string>

namespace game {
class Game;
}

namespace game::ui {

enum class MenuView { Main, Help, Pause, Settings, GameOver };

class MenuUI {
public:
    MenuView view = MenuView::Main;
    MenuView settingsBack = MenuView::Main;
    void draw(Game& g);
    float savedFlash = 0;   // "Сохранено" feedback timer
private:
    void drawMain(Game& g);
    void drawHelp(Game& g);
    void drawPause(Game& g);
    void drawSettings(Game& g);
    void drawGameOver(Game& g);
    float helpScroll_ = 0;
};

}  // namespace game::ui
