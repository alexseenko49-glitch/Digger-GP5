#include "game/ui/panel.h"
#include "game/ui/widgets.h"
#include "game/ui/icons.h"
#include "game/items.h"
#include "models/mesh_builder.h"
#include "core/assets.h"
#include "core/input.h"
#include <algorithm>

namespace game::ui {

void PanelUI::open(PanelDef def) {
    def_ = std::move(def);
    open_ = true;
    scroll_ = 0;
    cache_ = def_.entries ? def_.entries() : std::vector<PanelEntry>{};
}

void PanelUI::close() {
    if (!open_) return;
    open_ = false;
    auto cb = onClose;
    if (cb) cb();
}

bool PanelUI::pickIndex(int i) {
    if (!open_) return false;
    cache_ = def_.entries();
    if (i < 0 || i >= (int)cache_.size() || !cache_[i].pick) return false;
    auto f = cache_[i].pick;
    f();
    if (open_ && def_.entries) cache_ = def_.entries();
    return true;
}

bool PanelUI::draw() {
    if (!open_) return false;
    const Theme& T = theme();
    float s = S();
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(150);
    Rectangle fr = {W * 0.06f, H * 0.06f, W * 0.88f, H * 0.88f};
    frame(fr, def_.title);
    Rectangle closeR = {fr.x + fr.width - 150 * s, fr.y + 10 * s, 136 * s, 40 * s};
    if (button(closeR, "Закрыть", false) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_I) || IsKeyPressed(KEY_BACK)) {
        close();
        return false;
    }
    cache_ = def_.entries ? def_.entries() : std::vector<PanelEntry>{};
    Rectangle area = {fr.x + 16 * s, fr.y + 64 * s, fr.width - 32 * s, fr.height - (def_.footer.empty() ? 80 : 110) * s};
    float tile = 150 * s, gap = 10 * s;
    int cols = std::max(1, (int)((area.width + gap) / (tile + gap)));
    float tw = (area.width - gap * (cols - 1)) / cols;
    float th = tile * 1.05f;
    int rows = ((int)cache_.size() + cols - 1) / cols;
    float contentH = rows * (th + gap);
    // scrolling: wheel or drag inside the area
    scroll_ -= GetMouseWheelMove() * 60 * s;
    for (auto& p : core::input::pointers())
        if (!p.released && CheckCollisionPointRec(p.start, area)) scroll_ -= (p.pos.y - p.prev.y);
    scroll_ = std::clamp(scroll_, 0.0f, std::max(0.0f, contentH - area.height));
    if (cache_.empty()) core::drawTextCentered("Пусто", area, 26 * s, T.dim);
    for (auto& e : cache_) itemIcon(e.item);   // render icons before scissoring (RT rendering would be clipped)
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    int clicked = -1;
    for (size_t i = 0; i < cache_.size(); i++) {
        const PanelEntry& e = cache_[i];
        int c = (int)i % cols, r = (int)i / cols;
        Rectangle t = {area.x + c * (tw + gap), area.y + r * (th + gap) - scroll_, tw, th};
        if (t.y + t.height < area.y || t.y > area.y + area.height) continue;
        bool down = core::input::downIn(t);
        Color bg = e.disabled ? Color{40, 36, 32, 230} : e.highlight ? Color{70, 56, 24, 255} : down ? T.panel2 : Color{44, 36, 28, 255};
        DrawRectangleRounded(t, 0.12f, 6, bg);
        DrawRectangleRoundedLinesEx(t, 0.12f, 6, 1.5f * s, e.highlight ? T.accent : Color{255, 255, 255, 30});
        int rar = e.rarity >= 0 ? e.rarity : items::rarity(e.item);
        if (rar >= 0) {
            Color rc = models::hex(items::rarityColor(rar));
            DrawRectangleRoundedLinesEx(t, 0.12f, 6, 3 * s, Color{rc.r, rc.g, rc.b, 200});
            DrawRectangleRounded({t.x + 8 * s, t.y + 8 * s, 10 * s, 10 * s}, 0.5f, 4, rc);
        }
        float ic = t.height * 0.5f;
        drawItemIcon(e.item, {t.x + (t.width - ic) / 2, t.y + 8 * s, ic, ic});
        core::drawTextCentered(e.title.empty() ? e.item : e.title, {t.x + 4 * s, t.y + ic + 10 * s, t.width - 8 * s, 26 * s}, 19 * s, e.disabled ? T.dim : T.text, true);
        if (!e.sub.empty()) {
            auto lines = core::wrapText(e.sub, 14 * s, t.width - 10 * s);
            float y = t.y + ic + 36 * s;
            for (size_t k = 0; k < lines.size() && k < 2; k++) {
                Vector2 m = MeasureTextEx(core::uiFont(), lines[k].c_str(), 14 * s, 14 * s * 0.02f);
                DrawTextEx(core::uiFont(), lines[k].c_str(), {t.x + (t.width - m.x) / 2, y}, 14 * s, 14 * s * 0.02f, T.dim);
                y += 16 * s;
            }
        }
        if (!e.disabled && CheckCollisionPointRec(GetMousePosition(), area) && core::input::tappedIn(t)) clicked = (int)i;
    }
    EndScissorMode();
    if (!def_.footer.empty()) core::drawText(def_.footer, {fr.x + 20 * s, fr.y + fr.height - 38 * s}, 17 * s, T.dim);
    if (clicked >= 0 && cache_[clicked].pick) {
        auto f = cache_[clicked].pick;
        f();
    }
    return open_;
}

}  // namespace game::ui
