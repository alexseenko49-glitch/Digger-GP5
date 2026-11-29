// Progression: experience and levels, perks, achievements, statistics, tutorial tips, HUD
// feedback (pickup feed, banners), daily contracts on the notice board in the stairwell, the
// artifact collector in LambARDd, shelter discovery for the map.
#include "game/progression.h"
#include "game/game.h"
#include "game/builders.h"
#include "game/items.h"
#include "game/placeholders.h"
#include "game/ui/keypad.h"
#include "game/ui/panel.h"
#include "game/zone_builder.h"
#include "core/sfx.h"
#include "models/models.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace game {
using core::sfx::Id;

// ------------------------------------------------------------------ tables
const std::vector<PerkDef>& perkDefs() {
    static const std::vector<PerkDef> p = {
        {"silent", "Тихий шаг", "Шаги на 40% тише: крысы и диггеры слышат тебя хуже", 2},
        {"lungs", "Крепкие лёгкие", "Фильтр противогаза расходуется на 40% медленнее", 2},
        {"scavenger", "Барахольщик", "Артефакты попадаются в 1,6 раза чаще, пустой тайник обыскиваешь второй раз", 3},
        {"trader", "Торгаш", "+20% к цене продажи противогазов и артефактов", 3},
        {"tough", "Толстокожий", "Урон меньше на 28%, кровотечение вдвое реже", 4},
        {"electric", "Электрик", "Генераторы заводятся вдвое чаще, батарея фонаря садится на 40% медленнее", 4},
        {"endurance", "Выносливость", "Голод и жажда растут на 25% медленнее", 5}};
    return p;
}

const std::vector<AchievementDef>& achievementDefs() {
    static const std::vector<AchievementDef> a = {
        {"descent", "Первый спуск", "Спустись в бомбоубежище", [](const Game& g) { return g.statv("shelters") >= 1; }},
        {"crowbar", "Ломом по решётке", "Сорви решётку ломом целиком", [](const Game& g) { return g.statv("crowbar") >= 1; }},
        {"light", "Да будет свет", "Запусти генератор в убежище", [](const Game& g) { return g.statv("generators") >= 1; }},
        {"rats", "Крысолов", "Убей 10 крыс", [](const Game& g) { return g.statv("rats") >= 10; }},
        {"chem", "Химзащита", "Проведи 30 секунд в газе под защитой противогаза", [](const Game& g) { return g.statv("gasSec") >= 30; }},
        {"stalker", "Сталкер", "Набери дозу 50 и выживи", [](const Game& g) { return g.sv.rad >= 50 && !g.dead; }},
        {"masks", "Противогазник", "Добудь 10 противогазов", [](const Game& g) { return g.statv("masks") >= 10; }},
        {"trader", "Барыга", "Заработай продажами 1000 грн", [](const Game& g) { return g.statv("earned") >= 1000; }},
        {"collector", "Знаток старины", "Продай коллекционеру 5 артефактов", [](const Game& g) { return g.statv("artSold") >= 5; }},
        {"legend", "Легенда", "Найди легендарный артефакт", [](const Game& g) { return g.statv("legendary") >= 1; }},
        {"contracts", "Подрядчик", "Выполни 5 заказов с доски объявлений", [](const Game& g) { return g.statv("contracts") >= 5; }},
        {"digger", "Самооборона", "Прогони враждебного диггера", [](const Game& g) { return g.statv("diggers") >= 1; }},
        {"all", "Картограф", "Побывай во всех пяти убежищах", [](const Game& g) { return g.statv("shelters") >= 5; }},
        {"level5", "Ветеран", "Достигни 5 уровня", [](const Game& g) { return g.prog.level >= 5; }},
        {"story", "Внук радиста", "Найди деда в «Объекте-17»", [](const Game& g) { return g.story.done; }}};
    return a;
}

// ------------------------------------------------------------------ xp / perks / stats
int Game::xpForNext() const { return 60 + prog.level * 50; }

void Game::addXp(int v, const std::string& why) {
    if (v <= 0 || dead) return;
    prog.xp += v;
    fx.xpPopValue = fx.xpPop > 0 ? fx.xpPopValue + v : v;
    fx.xpPop = 1.6f;
    while (prog.xp >= xpForNext() && prog.level < 20) {
        prog.xp -= xpForNext();
        prog.level++;
        prog.perkPoints++;
        hp = 100;
        showBanner("Уровень " + std::to_string(prog.level), "Очко навыка: Журнал → Навыки", Color{232, 192, 48, 255});
        core::sfx::play(Id::LevelUp, 0.8f);
        showTip(11, "Новый уровень! Открой «Журнал» (J) → «Навыки» и выбери перк. Здоровье восстановлено.");
    }
}

bool Game::takePerk(const std::string& id) {
    if (prog.perkPoints <= 0 || hasPerk(id)) return false;
    for (auto& p : perkDefs()) {
        if (p.id != id) continue;
        if (prog.level < p.minLevel) { msg("Нужен уровень " + std::to_string(p.minLevel)); return false; }
        prog.perks.insert(id);
        prog.perkPoints--;
        core::sfx::play(Id::Achievement, 0.5f, 1.2f);
        msg("Навык изучен: " + p.name);
        save();
        return true;
    }
    return false;
}

void Game::stat(const std::string& k, int add) { prog.stats[k] += add; }
int Game::statv(const std::string& k) const {
    auto it = prog.stats.find(k);
    return it == prog.stats.end() ? 0 : it->second;
}

void Game::unlock(const std::string& id) {
    if (prog.achievements.count(id)) return;
    prog.achievements.insert(id);
    for (auto& a : achievementDefs())
        if (a.id == id) showBanner("Достижение: " + a.name, a.desc, Color{126, 217, 87, 255});
    core::sfx::play(Id::Achievement, 0.7f);
    addXp(25, "Достижение");
}

void Game::checkAchievements() {
    for (auto& a : achievementDefs())
        if (!prog.achievements.count(a.id) && a.done(*this)) unlock(a.id);
}

// ------------------------------------------------------------------ feedback
void Game::showTip(int bit, const std::string& text) {
    if (bit >= 0 && (prog.tutorial & (1u << bit))) return;
    if (bit >= 0) prog.tutorial |= 1u << bit;
    if (opts.fixedStep() && !opts.autotest) return;   // keep screenshots clean
    if (fx.tipT > 0) { fx.tipQueue.push_back(text); return; }
    fx.tip = text;
    fx.tipT = 9;
}

void Game::feedItem(const std::string& item, const std::string& text) {
    int r = items::rarity(item);
    Color c = r >= 0 ? models::hex(items::rarityColor(r)) : Color{240, 232, 215, 255};
    fx.feed.push_back({text.empty() ? "+ " + item : text, item, c, 3.5f});
    if (fx.feed.size() > 5) fx.feed.erase(fx.feed.begin());
    core::sfx::play(r >= items::Rare ? Id::Achievement : Id::Pickup, r >= items::Rare ? 0.45f : 0.5f, 1.0f + 0.05f * (float)fx.feed.size());
}

void Game::showBanner(const std::string& title, const std::string& sub, Color c) {
    fx.banner = title;
    fx.bannerSub = sub;
    fx.bannerColor = c;
    fx.bannerT = 3.5f;
}

int Game::sellBonus(int price) const { return hasPerk("trader") ? (int)std::lround(price * 1.2) : price; }

// ------------------------------------------------------------------ shelters on the map
void Game::discoverShelter(int i, bool quiet) {
    if (i < 0 || i >= (int)shelters.size() || shelters[i].discovered) return;
    shelters[i].discovered = true;
    if (!quiet) {
        feedItem("", "Отмечено на карте: убежище №" + std::to_string(i + 1));
        showTip(13, "Найденные люки отмечаются на карте: «Журнал» (J) → «Карта». Звёзды — уровень опасности.");
    }
}

void Game::onShelterEntered(Shelter& S) {
    std::string stars;
    for (int k = 0; k < 5; k++) stars += k <= S.tier ? "★" : "☆";
    if (!S.visited) {
        S.visited = true;
        S.discovered = true;
        stat("shelters");
        addXp(40, "Новое убежище");
        contractEvent(ContractKind::Explore, S.index);
    }
    showBanner("Убежище №" + std::to_string(S.index + 1), "Опасность " + stars, S.tier >= 3 ? Color{230, 90, 70, 255} : Color{232, 192, 48, 255});
    showTip(3, "Внизу опасно: следи за батареей фонаря, шумом шагов (присядь — тише), газом и радиацией. Чем больше звёзд опасности — тем ценнее добыча.");
}

// ------------------------------------------------------------------ contracts (notice board)
std::string contractTitle(const Game& g, int i) {
    const Contract& c = g.contracts[i];
    switch (c.kind) {
        case ContractKind::Masks: return "Принеси противогазы: " + c.item + " ×" + std::to_string(c.need);
        case ContractKind::Supply: return "Принеси: " + c.item + " ×" + std::to_string(c.need);
        case ContractKind::Rats: return "Убей крыс в убежищах: " + std::to_string(c.need);
        case ContractKind::Explore: return "Разведай убежище №" + std::to_string(c.shelter + 1);
        case ContractKind::Artifact: return std::string("Найди артефакт: ") + items::rarityName(c.need) + " или лучше";
    }
    return "";
}

std::string contractProgress(const Game& g, int i) {
    const Contract& c = g.contracts[i];
    switch (c.kind) {
        case ContractKind::Masks:
        case ContractKind::Supply: return std::to_string(std::min(g.inv.count(c.item), c.need)) + "/" + std::to_string(c.need);
        case ContractKind::Rats: return std::to_string(std::min(c.have, c.need)) + "/" + std::to_string(c.need);
        case ContractKind::Explore: return c.have ? "1/1" : "0/1";
        case ContractKind::Artifact: {
            for (auto& it : g.inv.items) if (items::rarity(it.name) >= c.need) return "1/1";
            return "0/1";
        }
    }
    return "";
}

void Game::refreshContracts() {
    if (contractsDay == prog.day && !contracts.empty()) return;
    contractsDay = prog.day;
    std::vector<Contract> keep;
    for (auto& c : contracts) if (c.accepted && !c.done) keep.push_back(c);
    contracts = keep;
    std::vector<ContractKind> kinds = {ContractKind::Masks, ContractKind::Supply, ContractKind::Rats, ContractKind::Explore, ContractKind::Artifact};
    std::shuffle(kinds.begin(), kinds.end(), rng);
    for (ContractKind k : kinds) {
        if (contracts.size() >= 4) break;
        Contract c;
        c.kind = k;
        int lv = std::min(prog.level, 8);
        switch (k) {
            case ContractKind::Masks: {
                static const std::vector<std::string> M = {"ГП-5", "ГП-5", "РПГ-67", "ГП-7", "ГП-9"};
                c.item = pick(M);
                c.need = 2 + randInt(0, lv > 3 ? 2 : 1);
                c.reward = (int)(items::maskPrice(c.item) * c.need * 1.4f) + 20;
                c.xp = 40 + c.need * 5;
                break;
            }
            case ContractKind::Supply: {
                static const std::vector<std::pair<std::string, int>> P = {{"Фильтр", 30}, {"Аптечка", 60}, {"Вода", 12}, {"Консервы", 30}, {"Батарейки", 15}};
                auto p = pick(P);
                c.item = p.first;
                c.need = 2 + randInt(0, 2);
                c.reward = (int)(p.second * c.need * 1.5f) + 15;
                c.xp = 25;
                break;
            }
            case ContractKind::Rats:
                c.need = 3 + randInt(0, 2) + lv / 3;
                c.reward = 15 * c.need + 20;
                c.xp = 30 + c.need * 3;
                break;
            case ContractKind::Explore: {
                std::vector<int> cand;
                for (auto& s : shelters) if (!s.visited) cand.push_back(s.index);
                if (cand.empty()) for (auto& s : shelters) cand.push_back(s.index);
                c.shelter = pick(cand);
                c.need = 1;
                c.reward = 50 + shelters[c.shelter].tier * 30;
                c.xp = 40 + shelters[c.shelter].tier * 10;
                break;
            }
            case ContractKind::Artifact:
                c.need = lv >= 4 && rand01() < 0.5f ? items::Rare : items::Uncommon;
                c.reward = 90 + c.need * 70;
                c.xp = 50 + c.need * 20;
                break;
        }
        contracts.push_back(c);
    }
}

bool Game::contractReady(const Contract& c) const {
    switch (c.kind) {
        case ContractKind::Masks:
        case ContractKind::Supply: return inv.count(c.item) >= c.need;
        case ContractKind::Rats: return c.have >= c.need;
        case ContractKind::Explore: return c.have > 0;
        case ContractKind::Artifact:
            for (auto& it : inv.items) if (items::rarity(it.name) >= c.need) return true;
            return false;
    }
    return false;
}

void Game::contractEvent(ContractKind k, int shelter) {
    for (auto& c : contracts) {
        if (!c.accepted || c.done || c.kind != k) continue;
        if (k == ContractKind::Rats) c.have++;
        if (k == ContractKind::Explore && shelter == c.shelter && !c.have) {
            c.have = 1;
            msg("Заказ выполнен: убежище разведано. Награда — у доски объявлений", 4);
        }
    }
}

bool Game::turnInContract(int i) {
    if (i < 0 || i >= (int)contracts.size()) return false;
    Contract& c = contracts[i];
    if (c.done) return false;
    if (!c.accepted) {
        int active = 0;
        for (auto& o : contracts) if (o.accepted && !o.done) active++;
        if (active >= 3) { msg("Можно взять не больше трёх заказов сразу"); return false; }
        c.accepted = true;
        if (c.kind == ContractKind::Explore) discoverShelter(c.shelter);
        core::sfx::play(Id::Click, 0.6f);
        msg("Заказ принят: " + contractTitle(*this, i));
        return true;
    }
    if (!contractReady(c)) { msg("Заказ ещё не выполнен: " + contractProgress(*this, i)); return false; }
    if (c.kind == ContractKind::Masks || c.kind == ContractKind::Supply) {
        for (int k = 0; k < c.need; k++) {
            if (worn == c.item && inv.count(c.item) == 1) worn.clear();
            inv.remove(c.item);
        }
        if (hand == c.item && !inv.has(c.item)) hand.clear();
    } else if (c.kind == ContractKind::Artifact) {
        int best = -1;
        for (size_t k = 0; k < inv.items.size(); k++) {
            int r = items::rarity(inv.items[k].name);
            if (r >= c.need && (best < 0 || r < items::rarity(inv.items[best].name))) best = (int)k;
        }
        if (best >= 0) inv.removeAt(best);
    }
    c.done = true;
    money += c.reward;
    stat("contracts");
    stat("earned", c.reward);
    core::sfx::play(Id::Coin, 0.8f);
    addXp(c.xp, "Заказ");
    msg("Заказ выполнен! +" + std::to_string(c.reward) + " грн");
    save();
    return true;
}

void Game::openBoard() {
    refreshContracts();
    busy = true;
    showTip(14, "Заказы: тапни карточку, чтобы взять (до трёх сразу). Выполнил — вернись к доске и тапни ещё раз за наградой. Новые — каждый игровой день.");
    ui::PanelDef d;
    d.title = "Доска объявлений · день " + std::to_string(prog.day);
    d.footer = "Тапни заказ: взять / сдать. Новые объявления появляются каждый игровой день.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        for (size_t i = 0; i < contracts.size(); i++) {
            const Contract& c = contracts[i];
            ui::PanelEntry e;
            e.item = c.kind == ContractKind::Masks || c.kind == ContractKind::Supply ? c.item
                     : c.kind == ContractKind::Artifact                              ? "Медаль «За отвагу»"
                     : c.kind == ContractKind::Rats                                  ? "Лом"
                                                                                     : "Компас ГО";
            e.title = contractTitle(*this, (int)i);
            std::string state = c.done ? "выполнен" : !c.accepted ? "тапни, чтобы взять" : contractReady(c) ? "готово — тапни за наградой" : "в работе " + contractProgress(*this, (int)i);
            e.sub = std::to_string(c.reward) + " грн · " + std::to_string(c.xp) + " XP · " + state;
            e.highlight = c.accepted && !c.done && contractReady(c);
            e.disabled = c.done;
            e.pick = [this, i]() { turnInContract((int)i); };
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

// ------------------------------------------------------------------ collector
int Game::artifactPrice(const std::string& n) const {
    const items::Artifact* a = items::artifact(n);
    if (!a) return 0;
    int p = a->price * (n == collectorWants ? 2 : 1);
    return sellBonus(p);
}

void Game::sellArtifact(int i) {
    if (i < 0 || i >= (int)inv.items.size() || !items::isArtifact(inv.items[i].name)) return;
    std::string n = inv.items[i].name;
    int p = artifactPrice(n);
    bool wanted = n == collectorWants;
    inv.removeAt(i);
    money += p;
    stat("earned", p);
    stat("artSold");
    core::sfx::play(Id::Coin, 0.8f);
    addXp(std::max(5, p / 10), "Продажа");
    if (wanted) collectorWants.clear();
    msg(std::string(wanted ? "Коллекционер: «То, что я искал!» " : "Коллекционер: «Беру». ") + n + " — " + std::to_string(p) + " грн");
}

void Game::openCollector() {
    if (collectorDay != prog.day || (collectorWants.empty() && collectorDay == 0)) {
        collectorDay = prog.day;
        std::vector<std::string> pool;
        for (auto& a : items::artifacts()) if (a.rarity >= items::Uncommon && a.rarity <= items::Epic) pool.push_back(a.name);
        collectorWants = pick(pool);
    }
    busy = true;
    ui::PanelDef d;
    d.title = "Коллекционер Аркадий";
    d.footer = "Скупаю артефакты эпохи ГО. Заказ дня — плачу вдвое. Новый заказ — каждый игровой день.";
    d.entries = [this]() {
        std::vector<ui::PanelEntry> v;
        ui::PanelEntry req;
        if (!collectorWants.empty()) {
            req.item = collectorWants;
            req.title = "Заказ дня: " + collectorWants;
            req.sub = std::string(items::rarityName(items::rarity(collectorWants))) + " · плачу " + std::to_string(artifactPrice(collectorWants)) + " грн";
        } else {
            req.item = "Значок ГО";
            req.title = "Заказ дня выполнен";
            req.sub = "Приходи завтра";
        }
        req.disabled = true;
        v.push_back(req);
        for (size_t i = 0; i < inv.items.size(); i++) {
            const std::string& n = inv.items[i].name;
            if (!items::isArtifact(n)) continue;
            ui::PanelEntry e;
            e.item = n;
            e.sub = std::string(items::rarityName(items::rarity(n))) + " · " + std::to_string(artifactPrice(n)) + " грн";
            e.highlight = n == collectorWants;
            e.pick = [this, i]() { sellArtifact((int)i); };
            v.push_back(e);
        }
        if (v.size() == 1) {
            ui::PanelEntry e;
            e.item = "Советская открытка";
            e.title = "Нет артефактов";
            e.sub = "Ищи их в тайниках убежищ";
            e.disabled = true;
            v.push_back(e);
        }
        return v;
    };
    panel->open(d);
}

// ------------------------------------------------------------------ world extras
void Game::buildExtras() {
    buildVaultZone(*this);
    placeDecals();
    // notice board in the stairwell, on the wall opposite the mailboxes
    world.addProp("sw", &noticeBoardMesh(), MatrixMultiply(MatrixRotateY(-PI / 2), MatrixTranslate(152.62f, 301.9f, -9.6f)));
    world.addInteract("sw", boxAt(152.5f, 301.9f, -9.6f, 0.3f, 1.1f, 1.7f), "Доска объявлений: заказы", [this]() { openBoard(); });
    // collector in LambARDd: a person behind a small display table
    {
        models::PersonStyle st;
        st.shirt = models::hex(0x3a3a4a);
        st.pants = models::hex(0x2a2420);
        StaticPerson p;
        p.model = std::make_shared<models::PersonModel>(models::buildPerson(st));
        p.zone = "lam";
        p.pos = {45.6f, 300, 1.8f};
        p.ry0 = p.ry = -PI / 2;
        people.push_back(p);
        ZoneBuilder B(world, "lam");
        BoundingBox t = B.bx(0.8f, 0.9f, 1.8f, 0x4a3020, 44.6f, 300.45f, 1.8f, (gfx::MatId)gfx::Mat::Wood);
        B.bx(0.7f, 0.25f, 1.6f, 0x9ab0b8, 44.6f, 301.03f, 1.8f, (gfx::MatId)gfx::Mat::Glass);
        B.wl(t);
        B.finish();
        int k = 0;
        for (const char* n : {"Значок ГО", "Медаль «За отвагу»", "Кассета с эфиром"})
            if (const gfx::MeshSet* ms = gameItemModel(n)) world.addProp("lam", ms, MatrixTranslate(44.6f, 300.93f, 1.3f + 0.5f * k++));
        world.addInteract("lam", boxAt(44.9f, 300.9f, 1.8f, 1.4f, 1.8f, 1.9f), "Коллекционер Аркадий: артефакты", [this]() { openCollector(); });
    }
    // story: hermetic door at the east end of the most dangerous shelter leads to «Объект-17»
    if (story.vault >= 0 && story.vault < (int)shelters.size()) {
        Shelter& S = shelters[story.vault];
        Zone* z = world.zone(S.zone);
        if (z) {
            float x = z->bounds.x1 - 0.45f;
            S.vaultAct = world.addInteract(S.zone, boxAt(x - 0.3f, -48.9f, S.z + 3, 0.6f, 2.4f, 1.6f), "Гермодверь: кодовый замок", [this]() {
                if (story.notes < 5) return msg("Гермодверь заперта. На кодовом замке выцарапано: «Т.» Код где-то в записках деда…", 5);
                busy = true;
                keypad->hint = "Код из записок деда: " + vaultCode();
                keypad->open("«Объект-17»", [this](const std::string& code) { tryVault(code); return story.vaultOpen; });
            });
        }
    }
}

// ------------------------------------------------------------------ per-frame bookkeeping
void Game::updateProgress(float dt) {
    // feedback timers
    for (auto& f : fx.feed) f.t -= dt;
    fx.feed.erase(std::remove_if(fx.feed.begin(), fx.feed.end(), [](const FeedEntry& f) { return f.t <= 0; }), fx.feed.end());
    if (fx.bannerT > 0) fx.bannerT -= dt;
    if (fx.xpPop > 0) fx.xpPop -= dt;
    if (fx.hurt > 0) fx.hurt = std::max(0.0f, fx.hurt - dt * 1.2f);
    if (fx.shake > 0) fx.shake = std::max(0.0f, fx.shake - dt);
    if (fx.tipT > 0) {
        fx.tipT -= dt;
        if (fx.tipT <= 0 && !fx.tipQueue.empty()) {
            fx.tip = fx.tipQueue.front();
            fx.tipQueue.erase(fx.tipQueue.begin());
            fx.tipT = 9;
        }
    }
    if (busy || dead) return;
    // discovery: hatches seen from up to 35 m away; the compass reveals them within 90 m
    if (zone == "out") {
        float range = inv.has("Компас ГО") ? 90.0f : 35.0f;
        for (auto& s : shelters)
            if (!s.discovered && std::hypot(s.x - player.pos.x, s.z + 4 - player.pos.z) < range) discoverShelter(s.index);
    }
    if (sv.inGas && maskLeak() < 0.3f) {
        static float acc = 0;
        acc += dt;
        if (acc >= 1) { acc -= 1; stat("gasSec"); }
    }
    static float achT = 0;
    achT += dt;
    if (achT > 0.5f) { achT = 0; checkAchievements(); }
    tutorialTick(dt);
}

void Game::tutorialTick(float dt) {
    static float t = 0;
    t += dt;
    if (!started || storyUI == nullptr) return;
    if (zone == "ap" && t > 3) showTip(0, "Подойди к двери и нажми «Действие» (E), чтобы выйти в подъезд. Рюкзак — I, журнал с картой и заданиями — J.");
    if (zone == "sw") showTip(1, "В подъезде висит доска объявлений: заказы за деньги и опыт. Подойди и нажми «Действие».");
    if (zone == "out" && !inv.has("Гаечный ключ")) showTip(2, "Зайди в «БТА» — купи гаечный ключ (10 грн) и фонарик. Без ключа решётку люка не снять.");
    if (zone == "out" && inv.has("Гаечный ключ") && hand != "Гаечный ключ" && hand != "Лом")
        showTip(10, "Возьми ключ в руку: «Рюкзак» → тапни ключ. Потом найди люк убежища (журнал → карта) и сними 7 прутьев.");
    for (auto& it : inv.items)
        if (items::isArtifact(it.name)) { showTip(12, "Артефакт! Их скупает коллекционер в «LambARDd»: чем выше редкость, тем дороже. У него бывает заказ дня — вдвое дороже."); break; }
}

}  // namespace game
