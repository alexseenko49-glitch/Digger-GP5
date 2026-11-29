// game/ui/journal.h — the journal: tasks (story, contracts, granny, collector, status),
// map (city with discovered shelters / plan of the current shelter), skills (level, perks,
// upgrades, statistics) and achievements. Touch friendly, opened with J or the HUD button.
#pragma once
#include "raylib.h"

namespace game {
class Game;
}

namespace game::ui {

enum class JournalTab { Tasks = 0, Map, Skills, Achievements, Count };

class JournalUI {
public:
    void open(int tab = 0);
    void close(Game& g);
    bool isOpen() const { return open_; }
    void draw(Game& g);
    JournalTab tab = JournalTab::Tasks;

private:
    void drawTasks(Game& g, Rectangle area);
    void drawMap(Game& g, Rectangle area);
    void drawSkills(Game& g, Rectangle area);
    void drawAchievements(Game& g, Rectangle area);
    bool open_ = false;
    float scroll_ = 0, contentH_ = 0;
};

}  // namespace game::ui
