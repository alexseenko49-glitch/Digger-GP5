// game/builders.h — zone layout builders (static geometry + collision + interactables).
#pragma once
#include "game/world.h"
#include <vector>

namespace game {

class Game;

// City ("out"). Returns no-go areas (playgrounds etc.) that shelters must avoid.
std::vector<Rect2> buildCity(Game& g);
// Shops, hospital, apartment, stairwell.
void buildInteriors(Game& g);

}  // namespace game
