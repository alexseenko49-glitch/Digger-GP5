// Mini story «Позывной деда»: prologue -> 3 notes in different shelters -> epilogue + reward.
#include "game/game.h"
#include "game/ui/story_ui.h"
#include "models/models.h"
#include "raymath.h"
#include <algorithm>

namespace game {

static constexpr int kNotes = 3;
static constexpr int kReward = 500;
static const char* kObj[kNotes] = {"Спустись в убежище и найди записку деда", "Найди следующую записку деда в другом убежище",
                                   "Последняя записка деда ждёт в новом убежище"};
static const std::vector<std::vector<std::string>> kNoteText = {
    {"Внучок, если читаешь это — значит, всё-таки полез. Я так и знал.",
     "Нас было пятеро радистов гражданской обороны. У каждого — своё убежище и своя рация. Нам велели молчать, и мы молчали.",
     "Вторую записку ищи в другом люке. Вниз ходи с фонарём и держи фильтр под рукой."},
    {"Три года назад Чопы заварили мой люк снаружи, пока я был внизу. Это не случайность.",
     "Кому-то выгодно, чтобы убежища стояли «закрытыми». Внизу склады: фильтры, аптечки, генераторы. И кто-то давно торгует ими втихаря.",
     "Я выбрался на технический этаж и жду. Последняя записка деда ждёт в новом убежище."},
    {"Я жив, внучок. Живу в нижних галереях и каждую пятницу выхожу в эфир — тихо, чтобы Чопы не засекли.",
     "Бабушка с лавки, что вечно просит хлеб, — наша. Она носит мне еду. Помогай ей.",
     "Теперь ты наш радист. Я оставил для тебя тайник — пригодится. И не лезь к Чопам без лома."}};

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

std::string Game::storyObjective() const {
    if (!started || !story.intro || story.done || story.notes >= kNotes) return "";
    return std::string(kObj[story.notes]) + " · " + std::to_string(story.notes) + "/" + std::to_string(kNotes);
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
    save();
    ui::StorySlide sl;
    sl.caption = "Записка деда · " + std::to_string(k + 1) + "/" + std::to_string(kNotes);
    sl.paras = kNoteText[k];
    sl.signature = "— Дед Тимофей";
    sl.button = "Закрыть";
    sl.note = true;
    busy = true;
    storyUI->open({sl}, [this]() {
        busy = false;
        if (story.notes >= kNotes && !story.done) {
            story.done = true;
            money += kReward;
            inv.bag = {3, 0};
            save();
            std::vector<ui::StorySlide> epi(2);
            epi[0].caption = epi[1].caption = "Эпилог";
            epi[0].paras = {"Ты сложил три записки в карман и поднялся к свету. Город шумел как прежде — но теперь ты знал: глубоко внизу кто-то ждёт, когда ты выйдешь в эфир."};
            epi[1].paras = {"Дед оставил тебе тайник — ты забрал его по пути домой."};
            epi[1].rewards = {"+" + std::to_string(kReward) + " грн", "Рюкзак диггера"};
            epi[1].ending = "Продолжение следует…";
            epi[1].button = "Играть дальше";
            busy = true;
            storyUI->open(epi, [this]() { busy = false; });
        } else {
            msg("Записка спрятана в карман. Ищи следующую в другом убежище", 5);
        }
    });
}

}  // namespace game
