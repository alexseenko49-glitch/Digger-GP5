// game/progression.h — static tables for perks and achievements (used by progression.cpp and
// the journal UI). Russian strings are i18n keys like everywhere else.
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace game {

class Game;

struct PerkDef {
    std::string id, name, desc;
    int minLevel;
};
const std::vector<PerkDef>& perkDefs();

struct AchievementDef {
    std::string id, name, desc;
    std::function<bool(const Game&)> done;
};
const std::vector<AchievementDef>& achievementDefs();

// contract card text ("Принеси 3 × ГП-7") and progress ("1/3")
std::string contractTitle(const Game& g, int i);
std::string contractProgress(const Game& g, int i);

}  // namespace game
