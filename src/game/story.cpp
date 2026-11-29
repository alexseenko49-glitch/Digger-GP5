// Story «Позывной деда»: prologue -> 5 notes in different shelters (notes 2..5 each carry one
// digit of the code) -> the hermetic door at the end of the most dangerous shelter ->
// the hidden bunker «Объект-17» with grandfather's radio -> epilogue + rewards.
#include "game/game.h"
#include "game/items.h"
#include "game/ui/keypad.h"
#include "game/ui/story_ui.h"
#include "game/zone_builder.h"
#include "core/sfx.h"
#include "models/models.h"
#include "raymath.h"
#include "tex/texgen.h"
#include <algorithm>

namespace game {

static constexpr int kNotes = 5;
static constexpr int kReward = 1500;
static const char* kObj[kNotes] = {"Спустись в убежище и найди записку деда", "Найди следующую записку деда в другом убежище",
                                   "Найди следующую записку деда в другом убежище", "Найди следующую записку деда в другом убежище",
                                   "Последняя записка деда ждёт в новом убежище"};
static const std::vector<std::vector<std::string>> kNoteText = {
    {"Внучок, если читаешь это — значит, всё-таки полез. Я так и знал.",
     "Нас было пятеро радистов гражданской обороны. У каждого — своё убежище и своя рация. Нам велели молчать, и мы молчали.",
     "Вторую записку ищи в другом люке. Вниз ходи с фонарём и держи фильтр под рукой."},
    {"Три года назад Чопы заварили мой люк снаружи, пока я был внизу. Это не случайность.",
     "Кому-то выгодно, чтобы убежища стояли «закрытыми». Внизу склады: фильтры, аптечки, генераторы. И кто-то давно торгует ими втихаря.",
     "В каждой записке я оставлю по цифре от гермодвери «Объекта-17». Собери все четыре."},
    {"Я жив, внучок. Живу в нижних галереях и каждую пятницу выхожу в эфир — тихо, чтобы Чопы не засекли.",
     "Бабушка с лавки, что вечно просит хлеб, — наша. Она носит мне еду. Помогай ей.",
     "Крысы внизу расплодились. Свети на них фонарём — они боятся света."},
    {"Чопы не просто заваривают люки. Они вывозят со складов ГО фильтры и противогазы и продают их втридорога.",
     "Аркадий из «LambARDd» знает больше, чем говорит. Он скупает старьё — и слухи тоже.",
     "Чем глубже, тем больше газа. Без запасного фильтра в дальние убежища не суйся."},
    {"Это последняя записка. «Объект-17» — командный бункер под самым опасным убежищем. Гермодверь — в конце коридора.",
     "Код из четырёх цифр ты уже знаешь. Приходи. Я буду ждать у рации."}};
static const char* kDigitLabel[4] = {"Первая цифра кода: ", "Вторая цифра кода: ", "Третья цифра кода: ", "Четвёртая цифра кода: "};

void Game::storyStart() {
    std::vector<ui::StorySlide> pro(3);
    pro[0].caption = pro[1].caption = pro[2].caption = "Пролог";
    pro[0].paras = {"Наверху — автобус в 17:25, дождь и бабушки на лавках. Под городом — убежища: тёмные, заброшенные, забытые всеми."};
    pro[1].paras = {"Твой дед Тимофей полжизни проработал радистом гражданской обороны. Три года назад он спустился в люк и не вернулся. Полиция только развела руками."};
    pro[2].paras = {"Сегодня утром в почтовый ящик упал конверт без марки. Внутри — клочок бумаги и несколько слов дедовым почерком: «Внучок, ищи в люках. Т.»"};
    pro[2].button = "Начать поиски";
    story.intro = true;
    busy = true;
    storyUI->open(pro, [this]() {
        busy = false;
        msg("Задание: найди записки деда в убежищах", 5.5f);
        save();
    });
}

std::string Game::vaultCode() const {
    unsigned h = seed * 2654435761u + 977u;
    std::string c;
    for (int k = 0; k < 4; k++) {
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        c += (char)('0' + (h >> 7) % 10);
    }
    return c;
}

std::string Game::storyObjective() const {
    if (!started || !story.intro || story.done) return "";
    if (story.notes < kNotes) return std::string(kObj[story.notes]) + " · " + std::to_string(story.notes) + "/" + std::to_string(kNotes);
    if (!story.vaultOpen) return "Открой гермодверь «Объекта-17» в убежище №" + std::to_string(story.vault + 1) + " · код " + vaultCode();
    return "Включи рацию деда в «Объекте-17»";
}

static void dropNote(Game& g, Shelter& s) {
    if (s.noteProp >= 0) g.world.removeProp(s.noteProp);
    if (s.noteAct >= 0) g.world.removeInteract(s.noteAct);
    s.noteProp = s.noteAct = -1;
}

void Game::storyEnterShelter(Shelter& S) {
    if (!started || story.done || story.notes >= kNotes) return;
    if (std::find(story.used.begin(), story.used.end(), S.zone) != story.used.end()) return;
    if (story.at != S.zone) {
        for (auto& o : shelters) dropNote(*this, o);
        story.at = S.zone;
    }
    if (S.noteProp < 0) {
        float x = S.x + 0.45f, z = S.z + 0.75f, y = -50;
        const gfx::MeshSet* ms = &models::cached("note", [](models::MeshBuilder& mb) { models::noteOnBox(mb); });
        S.noteProp = world.addProp(S.zone, ms, MatrixTranslate(x, y, z));
        int si = S.index;
        S.noteAct = world.addInteract(S.zone, {{x - 0.45f, y, z - 0.4f}, {x + 0.45f, y + 0.8f, z + 0.4f}}, "Записка деда",
                                      [this, si]() { storyTakeNote(shelters[si]); });
    }
    msg("Внизу, на ящике у лестницы, белеет листок. Загляни под ноги", 5.5f);
}

void Game::storyTakeNote(Shelter& S) {
    if (S.noteProp < 0) return;
    dropNote(*this, S);
    int k = story.notes++;
    story.used.push_back(S.zone);
    story.at.clear();
    money += 50;
    save();
    ui::StorySlide sl;
    sl.caption = "Записка деда · " + std::to_string(k + 1) + "/" + std::to_string(kNotes);
    sl.paras = kNoteText[k];
    if (k >= 1) sl.paras.push_back(std::string(kDigitLabel[k - 1]) + vaultCode()[k - 1]);
    sl.signature = "— Дед Тимофей";
    sl.button = "Закрыть";
    sl.note = true;
    sl.rewards = {"+50 грн", "+60 XP"};
    busy = true;
    core::sfx::play(core::sfx::Id::Pickup, 0.6f, 0.8f);
    storyUI->open({sl}, [this]() {
        busy = false;
        addXp(60, "Записка");
        if (story.notes >= kNotes) {
            discoverShelter(story.vault, true);
            showBanner("«Объект-17»", "Гермодверь в убежище №" + std::to_string(story.vault + 1) + " · код в журнале", Color{255, 160, 48, 255});
            msg("Код собран! Гермодверь «Объекта-17» — в конце коридора убежища №" + std::to_string(story.vault + 1), 6);
            return;
        }
        // grandfather hints where to look next: the safest shelter without a note yet
        int best = -1;
        for (auto& s : shelters) {
            if (std::find(story.used.begin(), story.used.end(), s.zone) != story.used.end()) continue;
            if (best < 0 || s.tier < shelters[best].tier) best = s.index;
        }
        if (best >= 0 && !shelters[best].discovered) {
            discoverShelter(best, true);
            msg("Записка спрятана в карман. На обороте — схема: убежище №" + std::to_string(best + 1) + " отмечено на карте", 6);
        } else {
            msg("Записка спрятана в карман. Ищи следующую в другом убежище", 5);
        }
    });
}

// ------------------------------------------------------------------ «Объект-17»
static constexpr float VX = 420, VZ = 420, VY = -50;

void buildVaultZone(Game& g) {
    if (g.world.zone("obj")) return;
    Zone& z = g.world.addZone("obj", {VX - 6, VX + 6, VZ - 4.5f, VZ + 4.5f}, VY, ZoneKind::Dark);
    z.lit = true;
    ZoneBuilder B(g.world, "obj");
    using gfx::Mat;
    auto M = [](Mat m) { return (gfx::MatId)m; };
    B.roomShell(VX, VZ, VY, 12, 9, 3.6f, 0x4a5a4a, 0x3a3a34, M(Mat::Concrete), M(Mat::Concrete));
    // radio desk
    B.mb.push();
    B.mb.translate(VX, VY, VZ - 3.7f);
    models::radioStation(B.mb);
    B.mb.pop();
    BoundingBox radio = boxAt(VX, VY + 0.6f, VZ - 3.7f, 2.2f, 1.2f, 0.8f);
    B.wl(radio);
    B.label(4.2f, 1.6f, 0.05f, VX, VY + 2.3f, VZ - 4.42f, tex::signMaterial("ОБЪЕКТ-17 · ПУНКТ СВЯЗИ", Color{30, 44, 30, 255}, Color{200, 232, 176, 255}, 512, 192, true));
    // bunk, table, shelves, map
    B.mb.push();
    B.mb.translate(VX - 4.6f, VY, VZ + 1.5f);
    models::bunkBed(B.mb, models::hex(0x5a6a4a));
    B.mb.pop();
    B.rect(VX - 5.05f, VX - 4.15f, VZ + 0.55f, VZ + 2.45f);
    B.wl(B.bx(1.6f, 0.08f, 0.9f, 0x6a4a2a, VX + 3.5f, VY + 0.8f, VZ + 2.5f, M(Mat::Wood)));
    B.bx(1.4f, 0.8f, 0.7f, 0x4a3420, VX + 3.5f, VY + 0.4f, VZ + 2.5f, M(Mat::Wood));
    B.label(2.6f, 1.6f, 0.05f, VX + 5.92f, VY + 1.9f, VZ, tex::blackboardMaterial(2));
    for (int k = 0; k < 3; k++) B.bx(0.5f, 0.9f, 0.6f, 0x4a5a3a, VX + 5.4f, VY + 0.45f, VZ - 2.6f + k * 0.7f, M(Mat::PaintedMetal));
    B.mb.push();
    B.mb.translate(VX - 5.55f, VY, VZ - 1.5f);
    models::hermeticDoor(B.mb);
    B.mb.pop();
    B.light({VX, VY + 3.2f, VZ}, {1.0f, 0.85f, 0.6f}, 1.1f, 12);
    B.light({VX, VY + 2.0f, VZ - 3.2f}, {0.5f, 1.0f, 0.55f}, 0.6f, 5);
    z.lights.push_back({{VX, VY + 3.2f, VZ}, {1.0f, 0.85f, 0.6f}, 1.1f, 12});
    z.lights.push_back({{VX, VY + 2.0f, VZ - 3.2f}, {0.5f, 1.0f, 0.55f}, 0.6f, 5});
    Game* gp = &g;
    B.ac(radio, "Рация деда: включить приём", [gp]() {
        if (gp->story.done) return gp->msg("Эфир молчит. Дед выйдет на связь в пятницу", 4);
        gp->finale();
    });
    B.ac(boxAt(VX - 5.4f, VY + 1.2f, VZ - 1.5f, 0.6f, 2.4f, 1.6f), "Гермодверь: выйти в убежище", [gp]() {
        if (gp->story.vault < 0) return;
        Shelter& S = gp->shelters[gp->story.vault];
        Zone* sz = gp->world.zone(S.zone);
        gp->tp(S.zone, sz ? sz->bounds.x1 - 2.2f : S.x, S.z + 3, PI / 2);
    });
    B.finish();
}

void Game::tryVault(const std::string& code) {
    if (code != vaultCode()) {
        core::sfx::play(core::sfx::Id::Hurt, 0.4f, 1.6f);
        msg("Замок пискнул и мигнул красным. Код неверный");
        return;
    }
    story.vaultOpen = true;
    busy = false;
    core::sfx::play(core::sfx::Id::Door, 1.0f, 0.6f);
    fx.shake = 0.3f;
    enterVault();
}

void Game::enterVault() {
    buildVaultZone(*this);
    clearRats();
    killDigger();
    tp("obj", VX - 4.2f, VZ - 1.5f, -PI / 2);
    msg("Гермодверь со скрежетом поддалась. За ней — свет", 5);
    save();
}

void Game::finale() {
    if (story.done) return;
    std::vector<ui::StorySlide> epi(3);
    for (auto& e : epi) e.caption = "Эпилог";
    epi[0].paras = {"За гермодверью — тёплый свет лампы, карта тоннелей на стене и рация, мигающая зелёным огоньком. Деда здесь нет — но на столе записка: «Включи приём»."};
    epi[1].paras = {"Сквозь треск пробивается знакомый голос: «Внучок… Ты дошёл. Я на дальнем посту, там, где Чопы меня не достанут. Бункер теперь твой»."};
    epi[2].paras = {"«Позывной у тебя теперь — „Гроза“. Выходи в эфир по пятницам. А склады ГО… пусть лучше достанутся людям, а не Чопам»."};
    epi[2].rewards = {"+" + std::to_string(kReward) + " грн", "Рюкзак диггера", "Золотой значок ГО", "+300 XP"};
    epi[2].ending = "Продолжение следует…";
    epi[2].button = "Играть дальше";
    busy = true;
    core::sfx::play(core::sfx::Id::Achievement, 0.8f, 0.8f);
    storyUI->open(epi, [this]() {
        busy = false;
        story.done = true;
        money += kReward;
        inv.bag = {3, 0};
        inv.add("Золотой значок ГО");
        stat("legendary");
        addXp(300, "Финал");
        save();
    });
}

}  // namespace game
