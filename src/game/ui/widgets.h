// game/ui/widgets.h — immediate-mode UI helpers (touch + mouse), shared theme.
#pragma once
#include "raylib.h"
#include <string>

namespace game::ui {

struct Theme {
    Color bg{14, 12, 10, 230}, panel{34, 28, 22, 245}, panel2{50, 40, 30, 255};
    Color accent{232, 192, 48, 255}, accent2{255, 176, 74, 255};
    Color text{240, 232, 215, 255}, dim{180, 168, 150, 255};
    Color good{126, 217, 87, 255}, bad{230, 90, 70, 255};
};
const Theme& theme();
float S();   // UI scale (screen height / 720)

// Draws a button and returns true when it was tapped/clicked this frame.
bool button(Rectangle r, const std::string& label, bool primary = false, bool enabled = true, float fontSize = 0);
// Button with title + subtitle (menu style)
bool bigButton(Rectangle r, const std::string& title, const std::string& sub, bool primary = false);
void frame(Rectangle r, const std::string& title);
// Item icon (rendered model or bundled PNG) in rect; falls back to a glyph tile.
void drawItemIcon(const std::string& item, Rectangle r);
void dimBackground(unsigned char a = 170);

}  // namespace game::ui
