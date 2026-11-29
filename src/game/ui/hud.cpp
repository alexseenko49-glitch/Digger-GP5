#include "game/ui/hud.h"
#include "game/game.h"
#include "game/items.h"
#include "game/progression.h"
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/i18n.h"
#include "core/input.h"
#include "core/platform.h"
#include "models/mesh_builder.h"
#include <algorithm>
#include <cmath>

namespace game::ui {

static Color withA(Color c, float a) { return Color{c.r, c.g, c.b, (unsigned char)(c.a * std::clamp(a, 0.0f, 1.0f))}; }

// slim stat bar with a glyph/label on the left
static void bar(float x, float y, float w, float h, float v, Color c, const std::string& label, bool pulse = false) {
    float s = S();
    DrawRectangleRounded({x, y, w, h}, 0.5f, 6, Color{0, 0, 0, 150});
    float k = std::clamp(v / 100.0f, 0.0f, 1.0f);
    Color fill = v < 25 ? Color{230, 70, 50, 255} : c;
    if (pulse && v < 25) fill = withA(fill, 0.55f + 0.45f * std::sin((float)GetTime() * 8));
    if (k > 0) DrawRectangleRounded({x + 2, y + 2, (w - 4) * k, h - 4}, 0.5f, 6, fill);
    core::drawText(label, {x + 8 * s, y + h * 0.1f}, h * 0.74f, WHITE, true);
}

static void chip(float& x, float y, const std::string& text, Color c) {
    float s = S();
    Vector2 m = core::measureText(text, 19 * s, true, false);
    DrawRectangleRounded({x, y, m.x + 20 * s, 32 * s}, 0.45f, 6, Color{0, 0, 0, 150});
    core::drawText(text, {x + 10 * s, y + 6 * s}, 19 * s, c, true, false);
    x += m.x + 28 * s;
}

struct Layout { Rectangle pause, act, jmp, crc, run, inv, jour, light, mask, heal; };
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
    L.jour = {W - bw - m, 70 * s + bh + 10 * s, bw, bh};
    // quick actions above the movement cluster
    float qw = (L.act.x + L.act.width - L.crc.x - 2 * 8 * s) / 3, qh = 50 * s, qy = L.run.y - qh - 12 * s;
    L.light = {L.crc.x, qy, qw, qh};
    L.mask = {L.crc.x + qw + 8 * s, qy, qw, qh};
    L.heal = {L.crc.x + 2 * (qw + 8 * s), qy, qw, qh};
    return L;
}

static bool showLight(Game& g) { return g.lightCond() < 3; }
static bool showMask(Game& g) { return g.inv.maskCount() > 0 || !g.worn.empty(); }
static bool showHeal(Game& g) { return g.inv.has("Бинт") || g.inv.has("Аптечка") || g.inv.has("Антирад"); }

void Hud::claim(Game& g) {
    Layout L = layout();
    core::input::pressedIn(L.pause);
    if (!core::touchUI() || g.hideHud) return;
    for (Rectangle r : {L.act, L.jmp, L.crc, L.run, L.inv, L.jour}) core::input::pressedIn(r);
    if (showLight(g)) core::input::pressedIn(L.light);
    if (showMask(g)) core::input::pressedIn(L.mask);
    if (showHeal(g)) core::input::pressedIn(L.heal);
}

// full-screen effects drawn under the HUD: gas mask lens, gas tint, damage, low health
static void drawOverlays(Game& g) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    if (!g.worn.empty() && !g.car.driving) {
        // two round lenses of a gas mask: dark ring around the view
        float r = H * 0.62f;
        Vector2 c = {W / 2, H / 2 + H * 0.04f};
        DrawRing(c, r, std::max(W, H) * 1.2f, 0, 360, 72, Color{4, 6, 4, 225});
        DrawRing(c, r - 6, r, 0, 360, 72, Color{40, 48, 40, 200});
        DrawRectangle((int)(W / 2 - 6), (int)(c.y + r * 0.55f), 12, (int)(H), Color{4, 6, 4, 225});
    }
    if (g.sv.inGas) {
        float leak = g.maskLeak();
        DrawRectangle(0, 0, (int)W, (int)H, Color{60, 120, 20, (unsigned char)(30 + 60 * leak)});
    }
    if (g.sv.rad > 40) DrawRectangle(0, 0, (int)W, (int)H, Color{120, 140, 20, (unsigned char)std::min(60.0f, (g.sv.rad - 40))});
    float hurt = std::max(g.fx.hurt, g.hp < 25 ? 0.35f + 0.15f * std::sin((float)GetTime() * 5) : 0.0f);
    if (hurt > 0.01f) {
        unsigned char a = (unsigned char)(200 * std::min(1.0f, hurt));
        float e = H * 0.22f;
        DrawRectangleGradientV(0, 0, (int)W, (int)e, Color{160, 0, 0, a}, Color{160, 0, 0, 0});
        DrawRectangleGradientV(0, (int)(H - e), (int)W, (int)e, Color{160, 0, 0, 0}, Color{160, 0, 0, a});
        DrawRectangleGradientH(0, 0, (int)e, (int)H, Color{160, 0, 0, a}, Color{160, 0, 0, 0});
        DrawRectangleGradientH((int)(W - e), 0, (int)e, (int)H, Color{160, 0, 0, 0}, Color{160, 0, 0, a});
    }
}

HudActions Hud::draw(Game& g) {
    HudActions a;
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    bool touch = core::touchUI();
    drawOverlays(g);

    if (!g.hideHud) {
        // ---- top-left: chips (money, backpack, level)
        float x = 16 * s, y = 14 * s;
        chip(x, y, std::to_string(g.money) + " " + core::tr("грн"), T.accent);
        chip(x, y, core::tr("Рюкзак") + " " + std::to_string(g.inv.used()) + "/" + std::to_string(g.inv.capacity()), g.inv.isFull() ? T.bad : T.text);
        {
            std::string lv = core::tr("Ур.") + " " + std::to_string(g.prog.level) + (g.prog.perkPoints > 0 ? " +" : "");
            Vector2 m = core::measureText(lv, 19 * s, true, false);
            float w = std::max(m.x + 20 * s, 90 * s);
            DrawRectangleRounded({x, y, w, 32 * s}, 0.45f, 6, Color{0, 0, 0, 150});
            core::drawText(lv, {x + 10 * s, y + 4 * s}, 19 * s, g.prog.perkPoints > 0 ? T.good : T.text, true, false);
            float k = (float)g.prog.xp / g.xpForNext();
            DrawRectangle((int)(x + 8 * s), (int)(y + 26 * s), (int)((w - 16 * s) * k), (int)(3 * s), T.accent);
            x += w + 8 * s;
        }
        if (!g.hand.empty()) chip(x, y, core::tr("в руке") + ": " + core::tr(g.hand), T.dim);
        // ---- bars: vitals + survival (shown when relevant)
        float bw = 200 * s, bh = 19 * s, by = 54 * s, step = 24 * s;
        bar(16 * s, by, bw, bh, g.hp, Color{210, 60, 60, 255}, g.sv.bleeding ? "♥ HP · кровь!" : "♥ HP", true);
        by += step;
        bar(16 * s, by, bw, bh, g.hunger, Color{220, 160, 60, 255}, "Еда");
        by += step;
        bar(16 * s, by, bw, bh, g.thirst, Color{70, 150, 230, 255}, "Вода");
        by += step;
        if (g.lightCond() < 3) {
            bar(16 * s, by, bw, bh, g.sv.battery, Color{232, 200, 60, 255}, std::string("⚡ ") + core::tr("Батарея") + (g.flashOn ? "" : " · выкл"), true);
            by += step;
        }
        if (!g.worn.empty()) {
            bar(16 * s, by, bw, bh, g.sv.filter, Color{126, 217, 87, 255}, core::tr("Фильтр") + " ×" + std::to_string(g.inv.count("Фильтр")), true);
            by += step;
        }
        if (g.inv.has("Счётчик радиации") || g.sv.rad > 15) {
            bool known = g.inv.has("Счётчик радиации");
            bar(16 * s, by, bw, bh, 100 - g.sv.rad, Color{184, 224, 32, 255},
                known ? "☢ " + core::tr("Доза") + " " + std::to_string((int)g.sv.rad) + (g.sv.radRate > 0 ? " ↑" : "") : std::string("☢ ?"));
            by += step;
        }
        float qy = by + 8 * s;
        // ---- objectives: story, granny, first active contract
        std::string obj = g.storyObjective();
        if (!obj.empty()) {
            core::drawText("Сюжет · дед", {16 * s, qy}, 15 * s, T.accent, true);
            qy += core::drawTextWrapped(obj, {16 * s, qy + 18 * s}, 16 * s, 360 * s, T.text) + 24 * s;
        }
        if (!g.grannyQuestText.empty()) {
            core::drawText("КВЕСТ · БАБУСЯ", {16 * s, qy}, 15 * s, T.accent, true);
            qy += core::drawTextWrapped(g.grannyQuestText, {16 * s, qy + 18 * s}, 16 * s, 360 * s, T.text) + 24 * s;
        }
        for (size_t i = 0; i < g.contracts.size(); i++) {
            const Contract& c = g.contracts[i];
            if (!c.accepted || c.done) continue;
            bool ready = g.contractReady(c);
            core::drawText("Заказ", {16 * s, qy}, 15 * s, ready ? T.good : T.accent, true);
            std::string t = core::tr(contractTitle(g, (int)i)) + " · " + (ready ? core::tr("готово") : contractProgress(g, (int)i));
            qy += core::drawTextWrapped(t, {16 * s, qy + 18 * s}, 16 * s, 360 * s, ready ? T.good : T.text) + 24 * s;
            break;
        }
        // ---- top-centre status pills in shelters: hazards + noise meter
        if (g.inShelter() && !g.busy) {
            std::vector<std::pair<std::string, Color>> pills;
            if (g.sv.inGas) pills.push_back({g.maskProtects() ? "ГАЗ · фильтр работает" : "ГАЗ! Надень противогаз", g.maskProtects() ? T.good : T.bad});
            if (g.sv.radRate > 0 && g.inv.has("Счётчик радиации")) pills.push_back({"☢ РАДИАЦИЯ", Color{220, 230, 60, 255}});
            if (g.sv.inWater) pills.push_back({"ВОДА: медленно и шумно", Color{90, 160, 240, 255}});
            if (g.digger.present && g.digger.hostile && g.digger.aware) pills.push_back({"ТЕБЯ ЗАМЕТИЛИ", T.bad});
            float px = W / 2, py = 14 * s;
            // noise meter
            {
                float nw = 150 * s, nh = 26 * s;
                Rectangle r = {px - nw / 2, py, nw, nh};
                DrawRectangleRounded(r, 0.5f, 6, Color{0, 0, 0, 150});
                core::drawText("Шум", {r.x + 10 * s, r.y + 4 * s}, 15 * s, T.dim, true);
                int bars = 6, lit = (int)std::ceil(g.sv.noise * bars - 0.01f);
                for (int k = 0; k < bars; k++) {
                    Color c = k < lit ? (k >= 4 ? T.bad : k >= 2 ? T.accent : T.good) : Color{255, 255, 255, 40};
                    float bh2 = (6 + k * 2.2f) * s;
                    DrawRectangle((int)(r.x + 62 * s + k * 13 * s), (int)(r.y + nh - 5 * s - bh2), (int)(9 * s), (int)bh2, c);
                }
                py += nh + 6 * s;
            }
            for (auto& [t, c] : pills) {
                Vector2 m = core::measureText(t, 17 * s, true);
                Rectangle r = {px - m.x / 2 - 12 * s, py, m.x + 24 * s, 28 * s};
                DrawRectangleRounded(r, 0.5f, 6, Color{0, 0, 0, 170});
                DrawRectangleRoundedLinesEx(r, 0.5f, 6, 1.5f * s, withA(c, 0.8f));
                core::drawText(t, {r.x + 12 * s, r.y + 5 * s}, 17 * s, c, true);
                py += 34 * s;
            }
        }
        // ---- compass (needs "Компас ГО", outdoors)
        if (g.inv.has("Компас ГО") && g.zone == "out" && !g.shelters.empty()) {
            float best = 1e9f;
            const Shelter* bs = nullptr;
            for (auto& sh : g.shelters) {
                float d = std::hypot(sh.x - g.player.pos.x, sh.z + 4.2f - g.player.pos.z);
                if (d < best) { best = d; bs = &sh; }
            }
            Vector2 c = {W - 70 * s, 230 * s};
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
                                   {0, 90 * s, W, 40 * s}, 26 * s, T.bad, true);
        if (g.car.driving)
            core::drawTextCentered(std::to_string((int)std::fabs(g.car.v * 3.6f)) + " км/ч", {0, H - 60 * s, W, 40 * s}, 28 * s, WHITE, true);
        // ---- pickup feed (right side, under the buttons)
        {
            float fy = 70 * s + 2 * 58 * s + 30 * s, fxr = W - 16 * s;
            for (auto& f : g.fx.feed) {
                float alpha = std::min(1.0f, f.t * 2.5f), slide = std::max(0.0f, (f.t - 3.2f) * 3) * 80 * s;
                std::string t = core::tr(f.text);
                Vector2 m = core::measureText(t, 18 * s, true, false);
                float ic = f.item.empty() ? 0 : 34 * s;
                float w = m.x + ic + 30 * s;
                Rectangle r = {fxr - w + slide, fy, w, 42 * s};
                DrawRectangleRounded(r, 0.35f, 6, Color{0, 0, 0, (unsigned char)(160 * alpha)});
                DrawRectangle((int)(r.x + r.width - 4 * s), (int)(r.y + 6 * s), (int)(3 * s), (int)(r.height - 12 * s), withA(f.color, alpha));
                if (!f.item.empty()) drawItemIcon(f.item, {r.x + 8 * s, r.y + 4 * s, ic, ic});
                core::drawText(t, {r.x + ic + 14 * s, r.y + 11 * s}, 18 * s, withA(f.color, alpha), true, false);
                fy += 48 * s;
            }
        }
        // ---- banner (level up, achievements, shelter name)
        if (g.fx.bannerT > 0) {
            float k = g.fx.bannerT, alpha = std::min(1.0f, std::min(k * 2, (3.5f - k) * 4));
            float by2 = H * 0.2f;
            Vector2 m = core::measureText(g.fx.banner, 34 * s, true);
            float bw2 = std::max(m.x, core::measureText(g.fx.bannerSub, 18 * s).x) + 80 * s;
            Rectangle r = {(W - bw2) / 2, by2, bw2, 84 * s};
            DrawRectangleRounded(r, 0.25f, 8, Color{10, 8, 6, (unsigned char)(200 * alpha)});
            DrawRectangle((int)(r.x + 30 * s), (int)(r.y + r.height - 6 * s), (int)(r.width - 60 * s), (int)(3 * s), withA(g.fx.bannerColor, alpha));
            core::drawTextCentered(g.fx.banner, {r.x, r.y + 8 * s, r.width, 42 * s}, 34 * s, withA(g.fx.bannerColor, alpha), true);
            core::drawTextCentered(g.fx.bannerSub, {r.x, r.y + 48 * s, r.width, 26 * s}, 18 * s, withA(T.text, alpha));
        }
        // ---- tutorial tip card
        if (g.fx.tipT > 0 && !g.fx.tip.empty()) {
            float alpha = std::min(1.0f, std::min(g.fx.tipT * 2, (9 - g.fx.tipT) * 4));
            float tw = std::min(620 * s, W * 0.5f);
            auto lines = core::wrapText(g.fx.tip, 18 * s, tw - 70 * s);
            float th = lines.size() * 23 * s + 44 * s;
            Rectangle r = {(W - tw) / 2, H * 0.2f + 96 * s, tw, th};
            DrawRectangleRounded(r, 0.15f, 8, Color{24, 20, 14, (unsigned char)(225 * alpha)});
            DrawRectangleRoundedLinesEx(r, 0.15f, 8, 2 * s, withA(T.accent, alpha * 0.8f));
            DrawCircleV({r.x + 28 * s, r.y + 28 * s}, 14 * s, withA(T.accent, alpha));
            core::drawTextCentered("!", {r.x + 14 * s, r.y + 14 * s, 28 * s, 28 * s}, 20 * s, withA(Color{30, 20, 6, 255}, alpha), true, false);
            core::drawText("Совет", {r.x + 52 * s, r.y + 10 * s}, 16 * s, withA(T.accent, alpha), true);
            float ly = r.y + 34 * s;
            for (auto& l : lines) {
                DrawTextEx(core::uiFont(), l.c_str(), {r.x + 52 * s, ly}, 18 * s, 18 * s * 0.02f, withA(T.text, alpha));
                ly += 23 * s;
            }
            if (core::input::tappedIn(r)) g.fx.tipT = std::min(g.fx.tipT, 0.3f);
        }
    }
    // ---- crosshair + hint (with key badge on desktop)
    if (!g.car.driving) {
        bool target = !g.hint.empty();
        DrawCircleV({W / 2, H / 2}, target ? 5 * s : 3 * s, target ? T.accent : Color{255, 255, 255, 180});
        if (g.swingT > 0) DrawRing({W / 2, H / 2}, 10 * s, 13 * s, 0, 360 * (g.swingT / 0.35f), 24, withA(T.accent, 0.8f));
        if (target && !g.hideHud) {
            std::string h = g.weld.active && g.hint == "Подняться по лестнице" ? "Бей по двери! (тапай)" : g.hint;
            bool enemy = h == "Крыса" || h == "Крысиный король" || (h == "Другой диггер" && g.digger.hostile);
            if (enemy) h = core::tr(h) + " · " + core::tr(g.meleeDamage() > 0 ? "ударить" : "пнуть (нужно оружие)");
            Vector2 m = core::measureText(h, 22 * s, false, !enemy);
            float badge = touch ? 0 : 34 * s;
            float w = m.x + 28 * s + badge;
            Rectangle r = {W / 2 - w / 2, H / 2 + 26 * s, w, 38 * s};
            DrawRectangleRounded(r, 0.4f, 6, Color{0, 0, 0, 160});
            if (enemy) DrawRectangleRoundedLinesEx(r, 0.4f, 6, 1.5f * s, T.bad);
            if (!touch) {
                Rectangle k = {r.x + 10 * s, r.y + 6 * s, 26 * s, 26 * s};
                DrawRectangleRounded(k, 0.25f, 4, T.accent);
                core::drawTextCentered("E", k, 18 * s, Color{30, 20, 6, 255}, true, false);
            }
            core::drawText(h, {r.x + 14 * s + badge, r.y + 7 * s}, 22 * s, enemy ? T.bad : WHITE, false, !enemy);
        }
        if (g.fx.xpPop > 0 && !g.hideHud) {
            float k = 1.6f - g.fx.xpPop;
            core::drawTextCentered("+" + std::to_string(g.fx.xpPopValue) + " XP", {W / 2 - 100 * s, H / 2 - 70 * s - k * 30 * s, 200 * s, 30 * s}, 24 * s,
                                   withA(T.accent, std::min(1.0f, g.fx.xpPop * 2)), true, false);
        }
    }
    // ---- message toast
    if (g.messageT > 0 && !g.message.empty()) {
        float alpha = std::min(1.0f, g.messageT * 3);
        float mw = std::min(W * 0.62f, 820 * s);
        auto lines = core::wrapText(g.message, 21 * s, mw - 40 * s);
        float mh = lines.size() * 27 * s + 20 * s;
        Rectangle r = {(W - mw) / 2, H * 0.74f - mh, mw, mh};
        DrawRectangleRounded(r, 0.2f, 6, Color{0, 0, 0, (unsigned char)(170 * alpha)});
        float y = r.y + 10 * s;
        for (auto& l : lines) {
            Vector2 m = MeasureTextEx(core::uiFont(), l.c_str(), 21 * s, 21 * s * 0.02f);
            DrawTextEx(core::uiFont(), l.c_str(), {W / 2 - m.x / 2, y}, 21 * s, 21 * s * 0.02f, Color{255, 255, 255, (unsigned char)(255 * alpha)});
            y += 27 * s;
        }
    }
    // ---- buttons (touch) / pause button (always)
    Layout L = layout();
    if (button(L.pause, "II", false, true, 22 * s)) a.pause = true;
    if (touch && !g.hideHud) {
        bool enemy = g.hint == "Крыса" || g.hint == "Крысиный король" || (g.hint == "Другой диггер" && g.digger.hostile);
        if (button(L.act, g.car.driving ? "Выйти" : enemy ? "Ударить" : "Действие", true)) a.action = true;
        if (button(L.jmp, "Прыжок")) a.jump = true;
        if (button(L.crc, g.player.crouch ? "Встать" : "Присесть")) a.crouch = true;
        if (button(L.run, runLatched ? "Идти" : "Бег")) { runLatched = !runLatched; a.runToggle = true; }
        if (button(L.inv, "Рюкзак")) a.inventory = true;
        if (button(L.jour, g.prog.perkPoints > 0 ? "Журнал •" : "Журнал")) a.journal = true;
        if (showLight(g) && button(L.light, g.sv.battery <= 0 && g.inv.has("Батарейки") ? "Батарейки" : "Фонарь", g.flashOn && g.sv.battery > 0, true, 17 * s)) a.light = true;
        if (showMask(g) && button(L.mask, g.worn.empty() ? "Противогаз" : "Снять", !g.worn.empty(), true, 17 * s)) a.mask = true;
        if (showHeal(g) && button(L.heal, "Лечение", g.sv.bleeding || g.hp < 40, true, 17 * s)) a.heal = true;
        const auto& ts = core::input::touchControls();
        if (ts.stickActive) {
            DrawCircleV(ts.stickCenter, ts.stickRadius, Color{255, 255, 255, 40});
            DrawCircleLinesV(ts.stickCenter, ts.stickRadius, Color{255, 255, 255, 90});
            DrawCircleV(ts.stickKnob, ts.stickRadius * 0.42f, Color{255, 255, 255, 120});
        }
    } else if (!touch && !g.hideHud) {
        // desktop: small key legend for the new quick actions
        std::string keys = "J " + core::tr("журнал") + " · F " + core::tr("фонарь") + " · G " + core::tr("противогаз") + " · H " + core::tr("лечение");
        core::drawText(keys, {16 * s, H - 30 * s}, 15 * s, withA(T.dim, 0.8f), false, false);
    }
    return a;
}

}  // namespace game::ui
