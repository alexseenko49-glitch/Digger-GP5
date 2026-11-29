#include "game/ui/journal.h"
#include "game/game.h"
#include "game/items.h"
#include "game/progression.h"
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/i18n.h"
#include "core/input.h"
#include "core/sfx.h"
#include "models/mesh_builder.h"
#include <algorithm>
#include <cmath>

namespace game::ui {

static Color hexc(unsigned h, unsigned char a = 255) { return models::hex(h, a); }

void JournalUI::open(int t) {
    open_ = true;
    tab = (JournalTab)std::clamp(t, 0, (int)JournalTab::Count - 1);
    scroll_ = 0;
}

void JournalUI::close(Game& g) {
    if (!open_) return;
    open_ = false;
    if (!g.dead) g.busy = g.descent.active || g.fade.active;
}

// rounded card with a coloured stripe; returns its rect
static Rectangle card(float x, float y, float w, float h, Color stripe) {
    float s = S();
    Rectangle r = {x, y, w, h};
    DrawRectangleRounded(r, 0.12f, 6, Color{44, 36, 28, 255});
    DrawRectangleRounded({x, y, 6 * s, h}, 0.8f, 4, stripe);
    return r;
}

static void meter(float x, float y, float w, float h, float v, Color c) {
    DrawRectangleRounded({x, y, w, h}, 0.5f, 6, Color{0, 0, 0, 120});
    if (v > 0) DrawRectangleRounded({x, y, w * std::clamp(v, 0.0f, 1.0f), h}, 0.5f, 6, c);
}

void JournalUI::draw(Game& g) {
    if (!open_) return;
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(185);
    Rectangle fr = {W * 0.04f, H * 0.04f, W * 0.92f, H * 0.92f};
    DrawRectangleRounded(fr, 0.03f, 8, T.panel);
    DrawRectangleRoundedLinesEx(fr, 0.03f, 8, 2 * s, Color{255, 176, 74, 70});
    // header: level badge + xp bar
    float hx = fr.x + 20 * s, hy = fr.y + 14 * s;
    DrawCircleV({hx + 24 * s, hy + 24 * s}, 24 * s, T.accent);
    core::drawTextCentered(std::to_string(g.prog.level), {hx, hy, 48 * s, 48 * s}, 26 * s, Color{30, 20, 6, 255}, true, false);
    core::drawText("Журнал диггера", {hx + 60 * s, hy}, 26 * s, T.accent, true);
    std::string xpTxt = core::tr("Уровень") + " " + std::to_string(g.prog.level) + " · " + std::to_string(g.prog.xp) + "/" + std::to_string(g.xpForNext()) + " XP";
    if (g.prog.perkPoints > 0) xpTxt += " · " + core::tr("очки навыков") + ": " + std::to_string(g.prog.perkPoints);
    meter(hx + 60 * s, hy + 34 * s, 260 * s, 8 * s, (float)g.prog.xp / g.xpForNext(), T.accent);
    core::drawText(xpTxt, {hx + 330 * s, hy + 27 * s}, 16 * s, g.prog.perkPoints > 0 ? T.good : T.dim, false, false);
    Rectangle closeR = {fr.x + fr.width - 150 * s, fr.y + 12 * s, 136 * s, 42 * s};
    if (button(closeR, "Закрыть") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_J) || IsKeyPressed(KEY_BACK)) {
        close(g);
        return;
    }
    // tabs
    const char* names[4] = {"Задания", "Карта", "Навыки", "Достижения"};
    float tw = std::min(200 * s, (fr.width - 40 * s - 30 * s) / 4), ty = fr.y + 70 * s;
    for (int i = 0; i < 4; i++) {
        std::string label = names[i];
        if (i == 2 && g.prog.perkPoints > 0) label += " •";
        if (button({fr.x + 20 * s + i * (tw + 10 * s), ty, tw, 46 * s}, label, (int)tab == i)) {
            tab = (JournalTab)i;
            scroll_ = 0;
            core::sfx::play(core::sfx::Id::Click, 0.5f);
        }
    }
    if (IsKeyPressed(KEY_M)) tab = JournalTab::Map;
    Rectangle area = {fr.x + 20 * s, ty + 60 * s, fr.width - 40 * s, fr.y + fr.height - (ty + 60 * s) - 16 * s};
    if (tab != JournalTab::Map) {
        scroll_ -= GetMouseWheelMove() * 60 * s;
        for (auto& p : core::input::pointers())
            if (!p.released && CheckCollisionPointRec(p.start, area)) scroll_ -= p.pos.y - p.prev.y;
        scroll_ = std::clamp(scroll_, 0.0f, std::max(0.0f, contentH_ - area.height));
    }
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    switch (tab) {
        case JournalTab::Tasks: drawTasks(g, area); break;
        case JournalTab::Map: drawMap(g, area); break;
        case JournalTab::Skills: drawSkills(g, area); break;
        case JournalTab::Achievements: drawAchievements(g, area); break;
        default: break;
    }
    EndScissorMode();
}

// ------------------------------------------------------------------ tasks
void JournalUI::drawTasks(Game& g, Rectangle area) {
    const Theme& T = theme();
    float s = S();
    float colW = area.width >= 900 * s ? (area.width - 16 * s) / 2 : area.width;
    float x = area.x, y = area.y - scroll_, y2 = y;
    float pad = 18 * s, tw = colW - 2 * pad;
    auto section = [&](float& yy, float xx, const std::string& title) {
        core::drawText(title, {xx, yy}, 17 * s, T.accent, true);
        yy += 26 * s;
    };
    // --- left column: story + quests
    section(y, x, "Сюжет · дед");
    {
        std::string obj = g.storyObjective();
        if (obj.empty()) obj = g.story.done ? "История завершена. Дед выходит в эфир по пятницам." : "—";
        float h = 0;
        std::vector<std::string> lines = core::wrapText(obj, 19 * s, tw);
        h = lines.size() * 24 * s + 64 * s;
        card(x, y, colW, h, T.accent);
        core::drawTextWrapped(obj, {x + pad, y + 12 * s}, 19 * s, tw, T.text);
        // collected code digits
        std::string code = g.vaultCode(), shown;
        for (int k = 0; k < 4; k++) shown += (g.story.notes >= k + 2 ? std::string(1, code[k]) : std::string("·")) + " ";
        core::drawText(core::tr("Записки") + ": " + std::to_string(g.story.notes) + "/5   " + core::tr("Код гермодвери") + ": " + shown,
                       {x + pad, y + h - 36 * s}, 17 * s, T.dim, false, false);
        y += h + 14 * s;
    }
    if (g.granny.active) {
        section(y, x, "Бабушка с лавки");
        float h = core::wrapText(g.grannyQuestText, 19 * s, tw).size() * 24 * s + 24 * s;
        card(x, y, colW, h, hexc(0xc07bff));
        core::drawTextWrapped(g.grannyQuestText, {x + pad, y + 12 * s}, 19 * s, tw, T.text);
        y += h + 14 * s;
    }
    section(y, x, "Заказы с доски объявлений");
    int shown = 0;
    for (size_t i = 0; i < g.contracts.size(); i++) {
        const Contract& c = g.contracts[i];
        if (!c.accepted || c.done) continue;
        shown++;
        bool ready = g.contractReady(c);
        float h = 74 * s;
        card(x, y, colW, h, ready ? T.good : hexc(0x4aa8ff));
        core::drawText(contractTitle(g, (int)i), {x + pad, y + 10 * s}, 19 * s, T.text, true);
        std::string sub = (ready ? core::tr("готово — сдай у доски") : core::tr("в работе") + " " + contractProgress(g, (int)i)) + " · " +
                          std::to_string(c.reward) + " " + core::tr("грн") + " · " + std::to_string(c.xp) + " XP";
        core::drawText(sub, {x + pad, y + 42 * s}, 16 * s, ready ? T.good : T.dim, false, false);
        y += h + 10 * s;
    }
    if (!shown) {
        float h = 54 * s;
        card(x, y, colW, h, T.dim);
        core::drawText("Нет активных заказов. Доска объявлений — в подъезде.", {x + pad, y + 16 * s}, 17 * s, T.dim);
        y += h + 14 * s;
    }
    // --- right column (or continued): collector + status
    float x2 = colW < area.width ? area.x + colW + 16 * s : x;
    if (colW >= area.width) y2 = y + 10 * s;
    section(y2, x2, "Коллекционер · LambARDd");
    {
        std::string t = g.collectorWants.empty() ? std::string("Загляни к Аркадию в «LambARDd»: он скупает артефакты.")
                                                 : core::tr("Заказ дня") + ": " + core::tr(g.collectorWants) + " · " + core::tr("плачу вдвое");
        float h = core::wrapText(t, 18 * s, tw).size() * 23 * s + 26 * s;
        card(x2, y2, colW, h, g.collectorWants.empty() ? T.dim : hexc(items::rarityColor(items::rarity(g.collectorWants))));
        core::drawTextWrapped(t, {x2 + pad, y2 + 12 * s}, 18 * s, tw, T.text);
        y2 += h + 14 * s;
    }
    section(y2, x2, "Состояние");
    {
        float h = 178 * s;
        card(x2, y2, colW, h, T.bad);
        float yy = y2 + 14 * s, bw = tw - 170 * s;
        auto row = [&](const std::string& name, float v, Color c, const std::string& val) {
            core::drawText(name, {x2 + pad, yy}, 17 * s, T.text);
            meter(x2 + pad + 150 * s, yy + 5 * s, bw, 10 * s, v, c);
            core::drawText(val, {x2 + pad + 160 * s + bw, yy}, 16 * s, T.dim, false, false);
            yy += 30 * s;
        };
        row("Здоровье", g.hp / 100, hexc(0xd23c3c), std::to_string((int)g.hp));
        row("Батарея", g.sv.battery / 100, hexc(0xe8c030), std::to_string((int)g.sv.battery) + "%");
        row("Фильтр", g.sv.filter / 100, hexc(0x7ed957), g.worn.empty() ? "—" : std::to_string((int)g.sv.filter) + "%");
        row("Доза", g.sv.rad / 100, hexc(0xb8e020), g.inv.has("Счётчик радиации") ? std::to_string((int)g.sv.rad) : "?");
        core::drawText(g.sv.bleeding ? "Кровотечение! Нужен бинт" : "Ран нет", {x2 + pad, yy}, 17 * s, g.sv.bleeding ? T.bad : T.good);
        y2 += h + 14 * s;
    }
    contentH_ = std::max(y, y2) + scroll_ - area.y;
}

// ------------------------------------------------------------------ map
void JournalUI::drawMap(Game& g, Rectangle area) {
    const Theme& T = theme();
    float s = S();
    contentH_ = area.height;
    bool plan = g.inShelter() || g.zone == "obj";
    const Shelter* cur = g.inShelter() ? g.curShelter() : nullptr;
    // legend column
    float legendW = std::min(300 * s, area.width * 0.3f);
    Rectangle mapR = {area.x, area.y, area.width - legendW - 16 * s, area.height};
    DrawRectangleRounded(mapR, 0.02f, 6, Color{24, 30, 22, 255});
    float lx = mapR.x + mapR.width + 16 * s, ly = area.y;
    if (plan && cur) {
        // ---- plan of the current shelter
        Zone* z = g.world.zone(cur->zone);
        Rect2 b = z ? z->bounds : Rect2{cur->x - 50, cur->x + 50, cur->z - 20, cur->z + 30};
        float k = std::min((mapR.width - 40 * s) / (b.x1 - b.x0), (mapR.height - 40 * s) / (b.z1 - b.z0));
        float ox = mapR.x + (mapR.width - (b.x1 - b.x0) * k) / 2, oz = mapR.y + (mapR.height - (b.z1 - b.z0) * k) / 2;
        auto P = [&](float x, float zz) { return Vector2{ox + (x - b.x0) * k, oz + (zz - b.z0) * k}; };
        DrawRectangleV(P(b.x0, b.z0), {(b.x1 - b.x0) * k, (b.z1 - b.z0) * k}, Color{60, 58, 52, 255});
        for (auto& r : cur->rooms) {
            Vector2 a = P(r.x0, r.z0);
            DrawRectangleV({a.x + 2, a.y + 2}, {(r.x1 - r.x0) * k - 4, (r.z1 - r.z0) * k - 4}, Color{86, 82, 72, 255});
            static const std::map<std::string, const char*> L = {{"tech", "ТЕХНИЧЕСКАЯ"}, {"gm", "СКЛАД ГО"}, {"class", "КЛАСС"}, {"water", "ВОДА"},
                                                                 {"store", "СКЛАД"}, {"radio", "РАДИОРУБКА"}, {"workshop", "МАСТЕРСКАЯ"}, {"sleep", "СПАЛЬНЯ"},
                                                                 {"kitchen", "СТОЛОВАЯ"}, {"med", "МЕДПУНКТ"}, {"toilet", "САНУЗЕЛ"}, {"empty", "КОМНАТА"}};
            auto it = L.find(r.type);
            core::drawTextCentered(it != L.end() ? it->second : "КОМНАТА", {a.x, a.y, (r.x1 - r.x0) * k, (r.z1 - r.z0) * k}, 12 * s, T.dim);
        }
        for (auto& h : cur->hazards) {
            if (!h.seen) continue;
            if (h.kind == HazardKind::Radiation) {
                Vector2 c = P(h.x, h.z);
                DrawCircleV(c, h.r * k, Color{220, 220, 40, 60});
                core::drawTextCentered("☢", {c.x - 12 * s, c.y - 12 * s, 24 * s, 24 * s}, 20 * s, Color{240, 230, 60, 255}, true, false);
            } else {
                Vector2 a = P(h.x0, h.z0);
                Color c = h.kind == HazardKind::Gas ? Color{110, 220, 60, 90} : Color{60, 130, 230, 90};
                DrawRectangleV(a, {(h.x1 - h.x0) * k, (h.z1 - h.z0) * k}, c);
            }
        }
        Vector2 ex = P(cur->x, cur->z + 4.2f);
        DrawCircleV(ex, 7 * s, T.good);
        core::drawText("↑ ВЫХОД", {ex.x + 10 * s, ex.y - 8 * s}, 14 * s, T.good, true);
        if (g.story.vault == cur->index && z) {
            Vector2 v = P(z->bounds.x1 - 0.5f, cur->z + 3);
            DrawCircleV(v, 8 * s, hexc(0xffa030));
        }
        Vector2 pp = P(g.player.pos.x, g.player.pos.z);
        Vector3 f = g.player.flatForward();
        Vector2 tip = {pp.x + f.x * 14 * s, pp.y + f.z * 14 * s}, l = {pp.x - f.z * 7 * s - f.x * 6 * s, pp.y + f.x * 7 * s - f.z * 6 * s},
                r = {pp.x + f.z * 7 * s - f.x * 6 * s, pp.y - f.x * 7 * s - f.z * 6 * s};
        DrawTriangle(tip, l, r, T.accent);
        DrawTriangle(tip, r, l, T.accent);
        core::drawText("Убежище №" + std::to_string(cur->index + 1), {lx, ly}, 22 * s, T.accent, true);
        ly += 34 * s;
        std::string stars;
        for (int q = 0; q < 5; q++) stars += q <= cur->tier ? "★" : "☆";
        core::drawText(core::tr("Опасность") + " " + stars, {lx, ly}, 18 * s, T.text, false, false);
        ly += 34 * s;
        for (auto [c, t] : {std::pair{Color{110, 220, 60, 255}, "Газ"}, {Color{60, 130, 230, 255}, "Затопление"}, {Color{240, 230, 60, 255}, "Радиация"}}) {
            DrawRectangleRounded({lx, ly + 3 * s, 18 * s, 14 * s}, 0.3f, 4, c);
            core::drawText(t, {lx + 28 * s, ly}, 17 * s, T.text);
            ly += 28 * s;
        }
        core::drawTextWrapped("Опасности отмечаются, когда ты подходишь к ним близко.", {lx, ly + 10 * s}, 15 * s, legendW, T.dim);
        return;
    }
    // ---- city map (400 x 400 m)
    float k = std::min((mapR.width - 20 * s) / 400.0f, (mapR.height - 20 * s) / 400.0f);
    float ox = mapR.x + mapR.width / 2, oz = mapR.y + mapR.height / 2;
    auto P = [&](float x, float zz) { return Vector2{ox + x * k, oz + zz * k}; };
    auto R = [&](float x0, float x1, float z0, float z1, Color c) {
        Vector2 a = P(x0, z0);
        DrawRectangleV(a, {(x1 - x0) * k, (z1 - z0) * k}, c);
    };
    R(-200, 200, -200, 200, Color{52, 74, 46, 255});
    R(-200, 200, -4.5f, 4.5f, Color{70, 70, 74, 255});
    R(-200, 200, -8, -5, Color{120, 120, 116, 255});
    R(-200, 200, 5, 8, Color{120, 120, 116, 255});
    R(-180, 180, -22.5f, -17.5f, Color{96, 96, 92, 255});
    R(-160, 160, 53.5f, 58.5f, Color{96, 96, 92, 255});
    for (auto& r : g.noGo) R(r.x0, r.x1, r.z0, r.z1, Color{70, 100, 60, 255});
    for (float x : {-120.f, -95.f, -70.f, -45.f, -20.f, 5.f, 30.f, 55.f, 80.f, 105.f}) R(x - 9, x + 9, -37, -27, Color{150, 140, 124, 255});
    for (float x : {-110.f, -60.f, -10.f, 40.f, 90.f}) R(x - 9, x + 9, -75, -65, Color{150, 140, 124, 255});
    for (float x : {-100.f, -50.f, 0.f, 50.f, 100.f}) R(x - 9, x + 9, 65, 75, Color{150, 140, 124, 255});
    struct Pin { float x, z; const char* name; Color c; };
    const Pin pins[] = {{0, 16, "БТА", hexc(0x4a8ad0)}, {22, 16, "LambARDd", hexc(0xc07bff)}, {-30, 16, "Четверочка", hexc(0x4ab04a)},
                        {46, 16, "Мебель", hexc(0xc08040)}, {70, 16, "Больница", hexc(0xe0e0e0)}, {-20, -32, "Дом", T.accent}};
    int pi = 0;
    for (auto& p : pins) {
        Vector2 c = P(p.x, p.z);
        R(p.x - 7, p.x + 7, p.z - 4, p.z + 4, p.c);
        Vector2 m = core::measureText(p.name, 12 * s, true);
        float ly2 = p.z < 0 ? c.y - 22 * s : (pi++ % 2 ? c.y + 8 * s : c.y + 22 * s);
        DrawRectangleRounded({c.x - m.x / 2 - 4 * s, ly2 - 1 * s, m.x + 8 * s, 16 * s}, 0.4f, 4, Color{0, 0, 0, 150});
        core::drawText(p.name, {c.x - m.x / 2, ly2}, 12 * s, p.c, true);
    }
    int found = 0;
    for (auto& sh : g.shelters) {
        if (!sh.discovered) continue;
        found++;
        Vector2 c = P(sh.x, sh.z + 4);
        Color tc = sh.tier >= 3 ? T.bad : sh.tier >= 1 ? T.accent2 : T.good;
        if (g.story.vault == sh.index && g.story.notes >= 5) DrawCircleV(c, 15 * s, hexc(0xffa030, 160));
        DrawCircleV(c, 11 * s, Color{20, 16, 12, 255});
        DrawCircleLinesV(c, 11 * s, tc);
        core::drawTextCentered(std::to_string(sh.index + 1), {c.x - 11 * s, c.y - 11 * s, 22 * s, 22 * s}, 15 * s, tc, true, false);
        std::string stars;
        for (int q = 0; q <= sh.tier; q++) stars += "★";
        core::drawText(stars + (sh.visited ? " ✓" : ""), {c.x + 13 * s, c.y - 9 * s}, 13 * s, tc, true, false);
    }
    // player arrow (surface position when underground)
    Vector3 pp3 = g.player.pos;
    if (g.zone != "out") {
        if (const Shelter* sh = g.curShelter()) pp3 = {sh->x, 0, sh->z + 6};
        else if (g.zone == "obj" && g.story.vault >= 0) pp3 = {g.shelters[g.story.vault].x, 0, g.shelters[g.story.vault].z + 6};
        else pp3 = {-20, 0, -26};
    }
    Vector2 pp = P(pp3.x, pp3.z);
    Vector3 f = g.zone == "out" ? g.player.flatForward() : Vector3{0, 0, -1};
    Vector2 tip = {pp.x + f.x * 14 * s, pp.y + f.z * 14 * s}, l = {pp.x - f.z * 7 * s - f.x * 6 * s, pp.y + f.x * 7 * s - f.z * 6 * s},
            r = {pp.x + f.z * 7 * s - f.x * 6 * s, pp.y - f.x * 7 * s - f.z * 6 * s};
    DrawCircleV(pp, 10 * s, Color{255, 255, 255, 60});
    DrawTriangle(tip, l, r, WHITE);
    DrawTriangle(tip, r, l, WHITE);
    // legend
    core::drawText("Карта города", {lx, ly}, 22 * s, T.accent, true);
    ly += 34 * s;
    core::drawText(core::tr("Найдено убежищ") + ": " + std::to_string(found) + "/" + std::to_string((int)g.shelters.size()), {lx, ly}, 18 * s, T.text, false, false);
    ly += 30 * s;
    int visited = 0;
    for (auto& sh : g.shelters) visited += sh.visited;
    core::drawText(core::tr("Пройдено") + ": " + std::to_string(visited), {lx, ly}, 18 * s, T.text, false, false);
    ly += 40 * s;
    for (auto [c, t] : {std::pair{T.good, "★ — безопасно"}, {T.accent2, "★★ — опасно"}, {T.bad, "★★★★ — смертельно"}}) {
        DrawCircleV({lx + 9 * s, ly + 10 * s}, 8 * s, c);
        core::drawText(t, {lx + 26 * s, ly}, 16 * s, T.text);
        ly += 28 * s;
    }
    ly += 10 * s;
    core::drawTextWrapped("Люки отмечаются, когда ты проходишь рядом (с компасом ГО — издалека), по запискам деда и по заказам.", {lx, ly}, 15 * s, legendW, T.dim);
}

// ------------------------------------------------------------------ skills
void JournalUI::drawSkills(Game& g, Rectangle area) {
    const Theme& T = theme();
    float s = S();
    float y = area.y - scroll_;
    float colW = area.width >= 900 * s ? (area.width - 16 * s) / 2 : area.width;
    core::drawText(g.prog.perkPoints > 0 ? core::tr("Очки навыков") + ": " + std::to_string(g.prog.perkPoints) + " — " + core::tr("выбери перк")
                                         : core::tr("Новые очки навыков дают уровни (опыт за вылазки, находки, заказы)."),
                   {area.x, y}, 18 * s, g.prog.perkPoints > 0 ? T.good : T.dim, true, false);
    y += 32 * s;
    const auto& P = perkDefs();
    float yL = y;
    for (size_t i = 0; i < P.size(); i++) {
        const PerkDef& p = P[i];
        float x = area.x + ((colW < area.width && i % 2) ? colW + 16 * s : 0);
        float cy = colW < area.width ? yL + (i / 2) * 92 * s : yL + i * 92 * s;
        bool has = g.hasPerk(p.id), can = !has && g.prog.perkPoints > 0 && g.prog.level >= p.minLevel;
        card(x, cy, colW, 82 * s, has ? T.good : can ? T.accent : T.dim);
        core::drawText(p.name, {x + 18 * s, cy + 10 * s}, 20 * s, has ? T.good : T.text, true);
        core::drawTextWrapped(p.desc, {x + 18 * s, cy + 38 * s}, 15 * s, colW - 190 * s, T.dim);
        Rectangle b = {x + colW - 150 * s, cy + 18 * s, 136 * s, 46 * s};
        std::string lbl = has ? "Изучено" : g.prog.level < p.minLevel ? core::tr("Уровень") + " " + std::to_string(p.minLevel) : "Изучить";
        if (button(b, lbl, can, can, 18 * s) && can) g.takePerk(p.id);
    }
    y = yL + (colW < area.width ? ((P.size() + 1) / 2) : P.size()) * 92 * s + 10 * s;
    core::drawText("Улучшения (верстак)", {area.x, y}, 17 * s, T.accent, true);
    y += 28 * s;
    for (auto& u : items::upgrades()) {
        int lv = u.id == "flash" ? g.prog.upFlash : u.id == "bag" ? g.prog.upBag : g.prog.upMask;
        card(area.x, y, area.width, 56 * s, lv ? hexc(0x4aa8ff) : T.dim);
        core::drawText(u.name, {area.x + 18 * s, y + 8 * s}, 19 * s, T.text, true);
        core::drawText(u.desc, {area.x + 18 * s, y + 32 * s}, 15 * s, T.dim);
        std::string pips;
        for (int k = 0; k < u.maxLevel; k++) pips += k < lv ? "■ " : "□ ";
        core::drawText(pips, {area.x + area.width - 120 * s, y + 16 * s}, 22 * s, lv ? hexc(0x4aa8ff) : T.dim, true, false);
        y += 64 * s;
    }
    y += 10 * s;
    core::drawText("Статистика", {area.x, y}, 17 * s, T.accent, true);
    y += 28 * s;
    const std::pair<const char*, const char*> st[] = {{"shelters", "Убежищ открыто"}, {"trips", "Вылазок"}, {"masks", "Противогазов добыто"},
                                                      {"rats", "Крыс убито"}, {"searched", "Тайников обыскано"}, {"crates", "Ящиков вскрыто"},
                                                      {"artSold", "Артефактов продано"}, {"contracts", "Заказов выполнено"}, {"earned", "Заработано, грн"}};
    int col = 0;
    float cw = area.width / 3;
    for (auto& [k, name] : st) {
        float x = area.x + col * cw;
        core::drawText(name, {x, y}, 16 * s, T.dim);
        core::drawText(std::to_string(g.statv(k)), {x + cw - 90 * s, y}, 16 * s, T.text, true, false);
        if (++col == 3) { col = 0; y += 26 * s; }
    }
    y += 30 * s;
    contentH_ = y + scroll_ - area.y;
}

// ------------------------------------------------------------------ achievements
void JournalUI::drawAchievements(Game& g, Rectangle area) {
    const Theme& T = theme();
    float s = S();
    const auto& A = achievementDefs();
    int cols = std::max(1, (int)(area.width / (330 * s)));
    float gap = 12 * s, cw = (area.width - gap * (cols - 1)) / cols, ch = 84 * s;
    float y0 = area.y - scroll_;
    int got = (int)g.prog.achievements.size();
    core::drawText(core::tr("Открыто") + ": " + std::to_string(got) + "/" + std::to_string((int)A.size()), {area.x, y0}, 18 * s, T.accent, true, false);
    y0 += 32 * s;
    for (size_t i = 0; i < A.size(); i++) {
        bool on = g.prog.achievements.count(A[i].id) != 0;
        float x = area.x + (i % cols) * (cw + gap), y = y0 + (i / cols) * (ch + gap);
        card(x, y, cw, ch, on ? T.good : Color{70, 62, 54, 255});
        DrawCircleV({x + 40 * s, y + ch / 2}, 22 * s, on ? T.good : Color{60, 54, 48, 255});
        core::drawTextCentered(on ? "★" : "?", {x + 18 * s, y + ch / 2 - 22 * s, 44 * s, 44 * s}, 24 * s, on ? Color{20, 40, 10, 255} : T.dim, true, false);
        core::drawText(A[i].name, {x + 74 * s, y + 12 * s}, 19 * s, on ? T.text : T.dim, true);
        core::drawTextWrapped(A[i].desc, {x + 74 * s, y + 40 * s}, 14 * s, cw - 86 * s, T.dim);
    }
    contentH_ = y0 + ((A.size() + cols - 1) / cols) * (ch + gap) + scroll_ - area.y;
}

}  // namespace game::ui
