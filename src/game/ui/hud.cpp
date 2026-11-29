#include "game/ui/hud.h"
#include "game/game.h"
#include "game/items.h"
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/i18n.h"
#include "core/input.h"
#include "core/platform.h"
#include <cmath>

namespace game::ui {

static void bar(float x, float y, float w, float h, float v, Color c, const char* label) {
    float s = S();
    DrawRectangleRounded({x, y, w, h}, 0.5f, 6, Color{0, 0, 0, 140});
    if (v > 0) DrawRectangleRounded({x + 2, y + 2, (w - 4) * std::min(1.0f, v / 100), h - 4}, 0.5f, 6, v < 25 ? Color{230, 70, 50, 255} : c);
    core::drawText(label, {x + 8 * s, y + h * 0.12f}, h * 0.72f, WHITE, true, false);
}

static void chip(float& x, float y, const std::string& text, Color c) {
    float s = S();
    Vector2 m = core::measureText(text, 20 * s, true, false);
    DrawRectangleRounded({x, y, m.x + 22 * s, 34 * s}, 0.45f, 6, Color{0, 0, 0, 150});
    core::drawText(text, {x + 11 * s, y + 7 * s}, 20 * s, c, true, false);
    x += m.x + 30 * s;
}

struct Layout { Rectangle pause, act, jmp, crc, run, inv; };
static Layout layout() {
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    float bw = 130 * s, bh = 58 * s, m = 14 * s;
    Layout L;
    L.pause = {W - 64 * s, 12 * s, 52 * s, 44 * s};
    L.act = {W - bw * 1.25f - m, H - bh * 1.5f - m, bw * 1.25f, bh * 1.5f};
    L.jmp = {L.act.x - bw - m, H - bh - m, bw, bh};
    L.crc = {L.act.x - bw - m, H - 2 * bh - 2 * m, bw, bh};
    L.run = {L.act.x, L.act.y - bh - m, L.act.width, bh};
    L.inv = {W - bw - m, 70 * s, bw, bh};
    return L;
}

void Hud::claim(Game& g) {
    Layout L = layout();
    core::input::pressedIn(L.pause);
    if (!core::touchUI() || g.hideHud) return;
    for (Rectangle r : {L.act, L.jmp, L.crc, L.run, L.inv}) core::input::pressedIn(r);
}

HudActions Hud::draw(Game& g) {
    HudActions a;
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    bool touch = core::touchUI();

    if (!g.hideHud) {
        // ---- top-left chips: money, backpack, masks, filters
        float x = 16 * s, y = 14 * s;
        chip(x, y, std::to_string(g.money) + " " + core::tr("грн"), T.accent);
        chip(x, y, core::tr("Рюкзак") + " " + std::to_string(g.inv.used()) + "/" + std::to_string(g.inv.capacity()), T.text);
        chip(x, y, core::tr("ГП") + " " + std::to_string(g.inv.maskCount()), T.text);
        chip(x, y, core::tr("Фильтр") + " " + std::to_string(g.inv.count("Фильтр")), T.text);
        if (!g.hand.empty()) chip(x, y, core::tr("в руке") + ": " + core::tr(g.hand), T.dim);
        // ---- bars
        float bw = 190 * s, bh = 20 * s, by = 56 * s;
        bar(16 * s, by, bw, bh, g.hp, Color{210, 60, 60, 255}, "HP");
        bar(16 * s, by + 26 * s, bw, bh, g.hunger, Color{220, 160, 60, 255}, "");
        core::drawText("Еда", {24 * s, by + 26 * s + 2 * s}, 16 * s, WHITE, true);
        bar(16 * s, by + 52 * s, bw, bh, g.thirst, Color{70, 150, 230, 255}, "");
        core::drawText("Вода", {24 * s, by + 52 * s + 2 * s}, 16 * s, WHITE, true);
        float qy = by + 84 * s;
        // ---- quest + story objective
        if (!g.grannyQuestText.empty()) {
            core::drawText("КВЕСТ · БАБУСЯ", {16 * s, qy}, 15 * s, T.accent, true);
            qy += core::drawTextWrapped(g.grannyQuestText, {16 * s, qy + 18 * s}, 17 * s, 360 * s, T.text) + 24 * s;
        }
        std::string obj = g.storyObjective();
        if (!obj.empty()) {
            core::drawText("Сюжет · дед", {16 * s, qy}, 15 * s, T.accent, true);
            core::drawTextWrapped(obj, {16 * s, qy + 18 * s}, 17 * s, 360 * s, T.text);
        }
        // ---- compass (needs "Компас ГО", outdoors)
        if (g.inv.has("Компас ГО") && g.zone == "out" && !g.shelters.empty()) {
            float best = 1e9f;
            const Shelter* bs = nullptr;
            for (auto& sh : g.shelters) {
                float d = std::hypot(sh.x - g.player.pos.x, sh.z + 4.2f - g.player.pos.z);
                if (d < best) { best = d; bs = &sh; }
            }
            Vector2 c = {W - 70 * s, 130 * s};
            DrawCircleV(c, 40 * s, Color{10, 8, 6, 150});
            DrawCircleLinesV(c, 40 * s, T.dim);
            float ang = g.player.yaw - std::atan2(g.player.pos.x - bs->x, g.player.pos.z - bs->z - 4.2f);
            Vector2 tip = {c.x + std::sin(ang) * 32 * s, c.y - std::cos(ang) * 32 * s};
            Vector2 l = {c.x + std::sin(ang + 2.6f) * 14 * s, c.y - std::cos(ang + 2.6f) * 14 * s};
            Vector2 r = {c.x + std::sin(ang - 2.6f) * 14 * s, c.y - std::cos(ang - 2.6f) * 14 * s};
            DrawTriangle(tip, r, l, T.bad);
            DrawTriangle(tip, l, r, T.bad);
            core::drawTextCentered(std::to_string((int)best) + " м", {c.x - 40 * s, c.y + 44 * s, 80 * s, 22 * s}, 18 * s, T.text, true);
        }
        // ---- weld timer
        if (g.weld.active)
            core::drawTextCentered("Заварка остынет через " + std::to_string((int)std::ceil(g.weld.t)) + " с. Бей по двери!",
                                   {0, 70 * s, W, 40 * s}, 26 * s, T.bad, true);
        if (g.car.driving)
            core::drawTextCentered(std::to_string((int)std::fabs(g.car.v * 3.6f)) + " км/ч", {0, H - 60 * s, W, 40 * s}, 28 * s, WHITE, true);
    }
    // ---- crosshair + hint
    if (!g.car.driving) {
        bool target = !g.hint.empty();
        DrawCircleV({W / 2, H / 2}, target ? 5 * s : 3 * s, target ? T.accent : Color{255, 255, 255, 180});
        if (target && !g.hideHud) {
            std::string h = g.weld.active && g.hint == "Подняться по лестнице" ? "Бей по двери! (тапай)" : g.hint;
            Vector2 m = core::measureText(h, 22 * s);
            DrawRectangleRounded({W / 2 - m.x / 2 - 14 * s, H / 2 + 26 * s, m.x + 28 * s, 38 * s}, 0.4f, 6, Color{0, 0, 0, 150});
            core::drawText(h, {W / 2 - m.x / 2, H / 2 + 33 * s}, 22 * s, WHITE);
        }
    }
    // ---- message toast
    if (g.messageT > 0 && !g.message.empty()) {
        float alpha = std::min(1.0f, g.messageT * 3);
        float mw = std::min(W * 0.8f, 900 * s);
        auto lines = core::wrapText(g.message, 22 * s, mw - 40 * s);
        float mh = lines.size() * 28 * s + 20 * s;
        Rectangle r = {(W - mw) / 2, H * 0.72f - mh, mw, mh};
        DrawRectangleRounded(r, 0.2f, 6, Color{0, 0, 0, (unsigned char)(170 * alpha)});
        float y = r.y + 10 * s;
        for (auto& l : lines) {
            Vector2 m = MeasureTextEx(core::uiFont(), l.c_str(), 22 * s, 22 * s * 0.02f);
            DrawTextEx(core::uiFont(), l.c_str(), {W / 2 - m.x / 2, y}, 22 * s, 22 * s * 0.02f, Color{255, 255, 255, (unsigned char)(255 * alpha)});
            y += 28 * s;
        }
    }
    // ---- buttons (touch) / pause button (always)
    Layout L = layout();
    if (button(L.pause, "II", false, true, 22 * s)) a.pause = true;
    if (touch && !g.hideHud) {
        Rectangle act = L.act, jmp = L.jmp, crc = L.crc, run = L.run, invR = L.inv;
        if (button(act, g.car.driving ? "Выйти" : "Действие", true)) a.action = true;
        if (button(jmp, "Прыжок")) a.jump = true;
        if (button(crc, g.player.crouch ? "Встать" : "Присесть")) a.crouch = true;
        if (button(run, runLatched ? "Идти" : "Бег")) { runLatched = !runLatched; a.runToggle = true; }
        if (button(invR, "Рюкзак")) a.inventory = true;
        const auto& ts = core::input::touchControls();
        if (ts.stickActive) {
            DrawCircleV(ts.stickCenter, ts.stickRadius, Color{255, 255, 255, 40});
            DrawCircleLinesV(ts.stickCenter, ts.stickRadius, Color{255, 255, 255, 90});
            DrawCircleV(ts.stickKnob, ts.stickRadius * 0.42f, Color{255, 255, 255, 120});
        }
    }
    return a;
}

}  // namespace game::ui
