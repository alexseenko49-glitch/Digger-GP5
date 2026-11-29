#include "game/ui/menu.h"
#include "game/game.h"
#include "game/items.h"
#include "game/ui/widgets.h"
#include "core/assets.h"
#include "core/audio.h"
#include "core/i18n.h"
#include "core/input.h"
#include <algorithm>

namespace game::ui {

static const char* kHelp =
    "Цель\n"
    "Ты в своей квартире, в кармане 100 грн. Выйди в подъезд, спустись по лестнице и на улице зайди в «БТА» — купи гаечный ключ (10 грн). "
    "Найди любое из 5 бомбоубежищ, сними решётку с люка, присядь и спускайся. Внизу ищи комнаты, ящики и ФВУ. Противогазы продавай в «LambARDd».\n\n"
    "Управление\n"
    "Касанием: левая часть экрана — идти, правая часть экрана — осматриваться, «Действие» или тап — взять, открыть, купить то, на что наведён «+». "
    "«Присесть», «Прыжок», «Бег» — кнопки на экране. «Рюкзак» — инвентарь: тап по вещи — в руку или съесть.\n"
    "Клавиатура: W A S D — ходить, мышь — осматриваться, Shift — бежать, Пробел — прыжок, E — действие, C — присесть, I — рюкзак, Esc / P — пауза.\n\n"
    "Советы\n"
    "Ключ нужно взять в руку через «Рюкзак» — иначе прутья решётки не снять. Лом из «БТА» срывает решётку целиком. "
    "Люк открывается только присев: нажми «Присесть» и подойди к нему. Внизу темно. В «БТА» продаются фонарик, налобник и химсвет. "
    "Компас ГО из «БТА» показывает стрелкой, где ближайший люк. Следи за шкалами здоровья, еды и воды. Еда и вода — в «Четверочке», аптечки — в «БТА». "
    "Противогаз в «LambARDd» стоит вдвое дороже, если продавать его вместе с фильтром. Чем лучше состояние, тем выше цена. "
    "В магазине «Мебель» на улице купи молоток и мебель: ставить её можно только дома, молотком. "
    "Бабушки на лавках могут заметить тебя при выходе из убежища (шанс 3%). Если рядом ходит полицейский, лучше не лезть в люк. "
    "Игра сохраняется сама — продолжить можно кнопкой «Играть».\n\n"
    "Опасности и развитие\n"
    "Убежища отличаются опасностью (звёзды на карте): в дальних — газ, радиация, затопленные комнаты и крысы, зато добыча ценнее. "
    "Противогаз защищает от газа только с фильтром, фильтр расходуется. Фонарю нужна батарея. Шум шагов привлекает крыс и диггеров: присядь, чтобы красться. "
    "Луч фонаря отпугивает крыс, лом, молоток или ключ в руке — оружие.\n"
    "За вылазки, находки и заказы ты получаешь опыт и уровни, за уровни — навыки (журнал, J). На верстаке можно улучшить фонарь, карманы и фильтры. "
    "Заказы — на доске объявлений в подъезде. Артефакты разной редкости скупает коллекционер в «LambARDd». "
    "Пять записок деда складываются в код от гермодвери «Объекта-17».\n"
    "Ещё в «БТА»: батарейки, бинты, антирад и счётчик радиации.\n"
    "Клавиши: J — журнал, M — карта, F — фонарь, G — противогаз, H — лечение.";

void MenuUI::draw(Game& g) {
    if (savedFlash > 0) savedFlash -= GetFrameTime();
    switch (view) {
        case MenuView::Main: drawMain(g); break;
        case MenuView::Help: drawHelp(g); break;
        case MenuView::Pause: drawPause(g); break;
        case MenuView::Settings: drawSettings(g); break;
        case MenuView::GameOver: drawGameOver(g); break;
    }
}

static void langRow(Game& g, float x, float y, float w) {
    float s = S();
    const char* codes[3] = {"ru", "uk", "en"};
    const char* names[3] = {"RU", "UA", "EN"};
    float bw = (w - 20 * s) / 3;
    for (int i = 0; i < 3; i++) {
        bool on = g.language == codes[i];
        if (button({x + i * (bw + 10 * s), y, bw, 44 * s}, names[i], on) && !on) {
            g.language = codes[i];
            g.rebuildForLanguage();
        }
    }
}

void MenuUI::drawMain(Game& g) {
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DrawRectangleGradientH(0, 0, (int)(W * 0.6f), (int)H, Color{8, 6, 4, 220}, Color{8, 6, 4, 0});
    float x = 60 * s, y = H * 0.12f;
    DrawRectangle((int)x, (int)y, (int)(26 * s), (int)(26 * s), Color{232, 116, 26, 255});
    DrawTriangle({x + 13 * s, y + 4 * s}, {x + 3 * s, y + 21 * s}, {x + 23 * s, y + 21 * s}, Color{29, 79, 156, 255});
    core::drawText("Гражданская оборона", {x + 36 * s, y + 2 * s}, 20 * s, T.dim, true);
    core::drawText("Диггер", {x, y + 40 * s}, 84 * s, T.text, true);
    core::drawText("ГП-5", {x + core::measureText("Диггер", 84 * s, true).x + 20 * s, y + 40 * s}, 84 * s, T.accent, true);
    core::drawTextWrapped("Найди бомбоубежище, спустись вниз и добудь противогазы.", {x, y + 140 * s}, 22 * s, 520 * s, T.dim);
    float by = y + 200 * s, bw = 440 * s, bh = 76 * s;
    bool save = g.hasSave();
    if (bigButton({x, by, bw, bh}, "Играть", save ? "Продолжить" : "Новая игра", true) || IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_ENTER)) {
        if (!save || !g.continueGame()) g.newGame(0);
        g.startPlaying();
        return;
    }
    by += bh + 14 * s;
    if (save && bigButton({x, by, bw, bh}, "Новая игра", "Прогресс будет сброшен")) {
        g.newGame(0);
        g.startPlaying();
        return;
    }
    if (save) by += bh + 14 * s;
    if (bigButton({x, by, bw, bh}, "Как играть", "Цель, управление, советы") || IsKeyPressed(KEY_THREE)) view = MenuView::Help;
    by += bh + 14 * s;
    if (bigButton({x, by, bw, bh}, "Настройки", "Графика и звук")) { settingsBack = MenuView::Main; view = MenuView::Settings; }
    by += bh + 20 * s;
    langRow(g, x, by, bw);
    // dossier
    Rectangle d = {W - 340 * s, H - 170 * s, 310 * s, 140 * s};
    DrawRectangleRounded(d, 0.1f, 6, Color{0, 0, 0, 150});
    core::drawText("Личное дело", {d.x + 16 * s, d.y + 12 * s}, 20 * s, T.accent, true);
    core::drawText(save ? "Сохранение найдено" : "Новый диггер", {d.x + 16 * s, d.y + 42 * s}, 18 * s, T.dim);
    core::drawText("Деньги", {d.x + 16 * s, d.y + 74 * s}, 16 * s, T.dim);
    core::drawText(std::to_string(save ? g.money : 100) + " " + core::tr("грн"), {d.x + 16 * s, d.y + 96 * s}, 24 * s, T.text, true, false);
}

void MenuUI::drawHelp(Game& g) {
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(200);
    Rectangle fr = {W * 0.08f, H * 0.06f, W * 0.84f, H * 0.88f};
    frame(fr, "Как играть");
    if (button({fr.x + fr.width - 150 * s, fr.y + 10 * s, 136 * s, 40 * s}, "Назад") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) {
        view = g.screen == Screen::Menu ? MenuView::Main : MenuView::Pause;
        return;
    }
    Rectangle area = {fr.x + 24 * s, fr.y + 70 * s, fr.width - 48 * s, fr.height - 90 * s};
    helpScroll_ -= GetMouseWheelMove() * 50 * s;
    for (auto& p : core::input::pointers()) if (!p.released && CheckCollisionPointRec(p.start, area)) helpScroll_ -= p.pos.y - p.prev.y;
    helpScroll_ = std::max(0.0f, helpScroll_);
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    float h = core::drawTextWrapped(kHelp, {area.x, area.y - helpScroll_}, 21 * s, area.width, T.text);
    EndScissorMode();
    helpScroll_ = std::min(helpScroll_, std::max(0.0f, h - area.height));
}

void MenuUI::drawPause(Game& g) {
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(170);
    float bw = 460 * s, bh = 72 * s, x = (W - bw) / 2, y = H * 0.16f;
    core::drawTextCentered("Пауза", {0, y - 70 * s, W, 60 * s}, 44 * s, T.accent, true);
    if (bigButton({x, y, bw, bh}, "Обратно к игре", "Продолжить с того же места", true)) { g.paused = false; return; }
    y += bh + 12 * s;
    if (bigButton({x, y, bw, bh}, "Настройки", "Графика и звук")) { settingsBack = MenuView::Pause; view = MenuView::Settings; return; }
    y += bh + 12 * s;
    if (bigButton({x, y, bw, bh}, "Сохранить", savedFlash > 0 ? "Сохранено" : "Записать прогресс сейчас")) {
        if (g.save()) savedFlash = 2.2f;
    }
    y += bh + 12 * s;
    if (bigButton({x, y, bw, bh}, "Как играть", "Цель, управление, советы")) { view = MenuView::Help; return; }
    y += bh + 12 * s;
    if (bigButton({x, y, bw, bh}, "На главный экран", "Прогресс сохранится")) { g.save(); g.returnToMenu(); }
}

static bool toggle(Rectangle r, const std::string& title, const std::string& desc, bool on) {
    const Theme& T = theme();
    float s = S();
    DrawRectangleRounded(r, 0.2f, 6, Color{40, 33, 26, 235});
    core::drawText(title, {r.x + 16 * s, r.y + 10 * s}, 22 * s, T.text, true);
    core::drawText(desc, {r.x + 16 * s, r.y + 38 * s}, 15 * s, T.dim);
    Rectangle k = {r.x + r.width - 90 * s, r.y + (r.height - 34 * s) / 2, 70 * s, 34 * s};
    DrawRectangleRounded(k, 0.5f, 8, on ? T.accent : Color{80, 70, 60, 255});
    DrawCircleV({on ? k.x + k.width - 17 * s : k.x + 17 * s, k.y + 17 * s}, 13 * s, WHITE);
    return core::input::tappedIn(r);
}

void MenuUI::drawSettings(Game& g) {
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(200);
    Rectangle fr = {(W - 640 * s) / 2, H * 0.05f, 640 * s, H * 0.9f};
    frame(fr, "Настройки");
    if (button({fr.x + fr.width - 150 * s, fr.y + 10 * s, 136 * s, 40 * s}, "Назад") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) {
        g.saveSettings();
        view = settingsBack;
        return;
    }
    float x = fr.x + 24 * s, w = fr.width - 48 * s, y = fr.y + 68 * s, rh = 66 * s;
    core::drawText("Звук", {x, y}, 18 * s, T.accent, true);
    y += 26 * s;
    bool m = core::audio::enabled(core::audio::Track::Menu), r = core::audio::enabled(core::audio::Track::Run);
    if (toggle({x, y, w, rh}, "Музыка в главном меню", "Играет по кругу, пока ты в меню", m)) core::audio::setEnabled(core::audio::Track::Menu, !m);
    y += rh + 8 * s;
    if (toggle({x, y, w, rh}, "Музыка при беге", "Включается, пока ты бежишь", r)) core::audio::setEnabled(core::audio::Track::Run, !r);
    y += rh + 14 * s;
    core::drawText("Графика", {x, y}, 18 * s, T.accent, true);
    y += 26 * s;
    const char* q[3] = {"Низкое", "Среднее", "Высокое"};
    float bw = (w - 20 * s) / 3;
    for (int i = 0; i < 3; i++)
        if (button({x + i * (bw + 10 * s), y, bw, 48 * s}, q[i], g.quality == i)) g.quality = i;
    y += 62 * s;
    core::drawText("Интерфейс", {x, y}, 18 * s, T.accent, true);
    y += 26 * s;
    if (toggle({x, y, w, rh}, "Спрятать интерфейс", "Без шкал и подсказок. Пауза — клавиша Esc", g.hideHud)) g.hideHud = !g.hideHud;
    y += rh + 14 * s;
    core::drawText("Язык", {x, y}, 18 * s, T.accent, true);
    y += 26 * s;
    langRow(g, x, y, w);
}

void MenuUI::drawGameOver(Game& g) {
    const Theme& T = theme();
    float s = S(), W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    dimBackground(215);
    bool arrested = g.deathReason.find("арестов") != std::string::npos;
    core::drawTextCentered(arrested ? "Арестован" : "Game Over", {0, H * 0.2f, W, 80 * s}, 64 * s, T.accent, true);
    core::drawTextCentered(g.deathReason, {W * 0.1f, H * 0.36f, W * 0.8f, 40 * s}, 26 * s, T.text);
    core::drawTextCentered("Вещи при тебе потеряны, деньги поделены пополам. Квартира, мебель и рюкзак остались.", {W * 0.1f, H * 0.44f, W * 0.8f, 40 * s}, 20 * s, T.dim);
    if (button({(W - 300 * s) / 2, H * 0.58f, 300 * s, 64 * s}, "Ещё раз", true) || IsKeyPressed(KEY_ENTER)) g.revive();
}

}  // namespace game::ui
