#include "game/ui/widgets.h"
#include "game/ui/icons.h"
#include "game/items.h"
#include "core/assets.h"
#include "core/input.h"
#include "core/platform.h"

namespace game::ui {

const Theme& theme() { static Theme t; return t; }
float S() { return core::uiScale(); }

bool button(Rectangle r, const std::string& label, bool primary, bool enabled, float fs) {
    const Theme& T = theme();
    Vector2 m = GetMousePosition();
    bool hover = enabled && !core::kAndroid && !core::input::cursorLocked() && CheckCollisionPointRec(m, r);
    bool down = enabled && core::input::downIn(r);
    Color bg = !enabled ? Color{60, 54, 48, 220} : primary ? (down ? T.accent2 : T.accent) : (down || hover ? T.panel2 : Color{40, 33, 26, 235});
    DrawRectangleRounded(r, 0.25f, 6, bg);
    DrawRectangleRoundedLinesEx(r, 0.25f, 6, 1.5f * S(), primary ? Color{120, 80, 0, 255} : Color{255, 255, 255, 40});
    core::drawTextCentered(label, {r.x + 6 * S(), r.y, r.width - 12 * S(), r.height}, fs > 0 ? fs : 22 * S(),
                           primary ? Color{26, 16, 6, 255} : (enabled ? T.text : T.dim), true);
    return enabled && core::input::tappedIn(r);
}

bool bigButton(Rectangle r, const std::string& title, const std::string& sub, bool primary) {
    const Theme& T = theme();
    bool down = core::input::downIn(r);
    bool hover = !core::kAndroid && !core::input::cursorLocked() && CheckCollisionPointRec(GetMousePosition(), r);
    Color bg = primary ? (down ? T.accent2 : T.accent) : (down || hover ? T.panel2 : Color{36, 30, 24, 230});
    DrawRectangleRounded(r, 0.2f, 6, bg);
    DrawRectangleRoundedLinesEx(r, 0.2f, 6, 1.5f * S(), Color{255, 255, 255, 40});
    Color tc = primary ? Color{26, 16, 6, 255} : T.text;
    core::drawText(title, {r.x + 18 * S(), r.y + r.height * 0.14f}, 28 * S(), tc, true);
    core::drawText(sub, {r.x + 18 * S(), r.y + r.height * 0.58f}, 17 * S(), primary ? Color{60, 40, 10, 255} : T.dim);
    return core::input::tappedIn(r);
}

void frame(Rectangle r, const std::string& title) {
    const Theme& T = theme();
    DrawRectangleRounded(r, 0.04f, 8, T.panel);
    DrawRectangleRoundedLinesEx(r, 0.04f, 8, 2 * S(), Color{255, 176, 74, 70});
    core::drawText(title, {r.x + 20 * S(), r.y + 14 * S()}, 28 * S(), T.accent, true);
    DrawRectangle((int)(r.x + 16 * S()), (int)(r.y + 52 * S()), (int)(r.width - 32 * S()), (int)(2 * S()), Color{255, 176, 74, 60});
}

void drawItemIcon(const std::string& item, Rectangle r) {
    DrawRectangleRounded(r, 0.2f, 6, Color{0, 0, 0, 110});
    const Texture2D* t = itemIcon(item);
    if (t) {
        Rectangle src = {0, 0, (float)t->width, (float)t->height};
        if (t->id && iconIsRenderTarget(item)) src.height = -src.height;
        DrawTexturePro(*t, src, r, {0, 0}, 0, WHITE);
    } else {
        core::drawTextCentered(items::glyph(item), r, r.height * 0.45f, theme().accent, true, false);
    }
}

void dimBackground(unsigned char a) { DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, a}); }

}  // namespace game::ui
