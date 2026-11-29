// core/assets.h — fonts (Cyrillic atlas), text drawing helpers, image icons.
#pragma once
#include "raylib.h"
#include <string>
#include <vector>

namespace core {

void assetsInit();      // after InitWindow: loads fonts (DejaVu Sans regular + bold) with Cyrillic glyphs
void assetsShutdown();

const Font& uiFont(bool bold = false);

// All text helpers translate the string with core::tr() first (pass translate=false to skip).
void drawText(const std::string& s, Vector2 pos, float size, Color c, bool bold = false, bool translate = true);
void drawTextCentered(const std::string& s, Rectangle r, float size, Color c, bool bold = false, bool translate = true);
Vector2 measureText(const std::string& s, float size, bool bold = false, bool translate = true);
// Word-wraps (after translation) into lines no wider than maxWidth.
std::vector<std::string> wrapText(const std::string& s, float size, float maxWidth, bool bold = false, bool translate = true);
// Draws wrapped text, returns total height.
float drawTextWrapped(const std::string& s, Vector2 pos, float size, float maxWidth, Color c, bool bold = false, float lineGap = 1.25f);

// Texture loaded from assets/<rel> (cached). Returns nullptr when missing.
const Texture2D* imageTexture(const std::string& rel);

}  // namespace core
