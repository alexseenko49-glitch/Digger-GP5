// game/ui/icons.h — inventory icons: bundled PNGs from the original (4 gas masks) or the
// item's 3D model rendered once into a small render texture.
#pragma once
#include "raylib.h"
#include <string>

namespace game::ui {

const Texture2D* itemIcon(const std::string& item);
bool iconIsRenderTarget(const std::string& item);   // render textures are stored upside down
void unloadIcons();

}  // namespace game::ui
