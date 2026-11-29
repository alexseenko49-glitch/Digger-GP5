// Save game + settings (core::KeyValueStore text files; Android: app internal storage).
#include "game/game.h"
#include "core/audio.h"
#include "core/platform.h"
#include "core/save.h"
#include <algorithm>
#include <cstdlib>

namespace game {

static const char* kSaveFile = "digger_save.txt";
static const char* kSettingsFile = "digger_settings.txt";

static std::string invToStr(const InvItem& i) { return i.name + "|" + std::to_string(i.cond); }
static InvItem strToInv(const std::string& s) {
    auto p = core::splitStr(s, '|');
    return {p[0], p.size() > 1 ? atoi(p[1].c_str()) : 0};
}

bool Game::hasSave() const {
    core::KeyValueStore kv;
    return kv.loadFrom(core::savePath(kSaveFile)) && kv.has("seed");
}

bool Game::save() {
    if (dead || !started) return false;
    core::KeyValueStore kv;
    kv.setInt("version", 1);
    kv.setInt("seed", seed);
    kv.setInt("money", money);
    std::vector<std::string> L;
    for (auto& i : inv.items) L.push_back(invToStr(i));
    kv.setList("inv", L);
    kv.setInt("bag.level", inv.bag.level);
    kv.setInt("bag.cond", inv.bag.cond);
    kv.setFloat("hp", hp);
    kv.setFloat("hunger", hunger);
    kv.setFloat("thirst", thirst);
    kv.setFloat("tod", tod);
    kv.set("hand", hand);
    kv.set("worn", worn);
    L.clear();
    for (auto& i : kitchenFridge) L.push_back(invToStr(i));
    kv.setList("fridge", L);
    L.clear();
    for (auto& p : placed) {
        std::vector<std::string> f;
        for (auto& i : p.fridge) f.push_back(i.name + ":" + std::to_string(i.cond));
        L.push_back(p.name + "|" + std::to_string(p.x) + "|" + std::to_string(p.z) + "|" + std::to_string(p.a) + "|" + core::joinStr(f, ';'));
    }
    kv.setList("placed", L);
    kv.setInt("story.intro", story.intro);
    kv.setInt("story.notes", story.notes);
    kv.set("story.at", story.at);
    kv.setList("story.used", story.used);
    kv.setInt("story.done", story.done);
    kv.setInt("granny.active", granny.active);
    kv.setList("granny.wants", granny.wants);
    kv.setInt("granny.reward", granny.reward);
    // ---- v2: survival, progression, contracts, shelters, story finale
    kv.setInt("version", 2);
    kv.setFloat("sv.battery", sv.battery);
    kv.setFloat("sv.filter", sv.filter);
    kv.setFloat("sv.rad", sv.rad);
    kv.setInt("sv.bleeding", sv.bleeding);
    kv.setInt("flashOn", flashOn);
    kv.setInt("prog.xp", prog.xp);
    kv.setInt("prog.level", prog.level);
    kv.setInt("prog.points", prog.perkPoints);
    kv.setList("prog.perks", std::vector<std::string>(prog.perks.begin(), prog.perks.end()));
    kv.setInt("prog.upFlash", prog.upFlash);
    kv.setInt("prog.upBag", prog.upBag);
    kv.setInt("prog.upMask", prog.upMask);
    kv.setList("prog.ach", std::vector<std::string>(prog.achievements.begin(), prog.achievements.end()));
    L.clear();
    for (auto& [k, v] : prog.stats) L.push_back(k + "|" + std::to_string(v));
    kv.setList("prog.stats", L);
    kv.setInt("prog.tutorial", prog.tutorial);
    kv.setInt("prog.day", prog.day);
    L.clear();
    for (auto& c : contracts)
        L.push_back(std::to_string((int)c.kind) + "|" + c.item + "|" + std::to_string(c.need) + "|" + std::to_string(c.have) + "|" + std::to_string(c.shelter) + "|" +
                    std::to_string(c.reward) + "|" + std::to_string(c.xp) + "|" + std::to_string(c.accepted) + "|" + std::to_string(c.done));
    kv.setList("contracts", L);
    kv.setInt("contracts.day", contractsDay);
    kv.set("collector.wants", collectorWants);
    kv.setInt("collector.day", collectorDay);
    L.clear();
    for (auto& sh : shelters) L.push_back(std::to_string(sh.visited) + "|" + std::to_string(sh.discovered) + "|" + std::to_string(sh.searched));
    kv.setList("shelters", L);
    kv.setInt("story.vaultOpen", story.vaultOpen);
    return kv.saveTo(core::savePath(kSaveFile));
}

bool Game::load() {
    core::KeyValueStore kv;
    if (!kv.loadFrom(core::savePath(kSaveFile)) || !kv.has("seed")) return false;
    newGame((unsigned)kv.getInt("seed", 1));   // resets state and rebuilds the world from the seed
    money = (int)kv.getInt("money", 100);
    inv.items.clear();
    for (auto& s : kv.getList("inv")) inv.items.push_back(strToInv(s));
    inv.bag = {(int)kv.getInt("bag.level"), (int)kv.getInt("bag.cond")};
    hp = (float)kv.getFloat("hp", 100);
    hunger = (float)kv.getFloat("hunger", 100);
    thirst = (float)kv.getFloat("thirst", 100);
    tod = (float)kv.getFloat("tod", 0.25);
    hand = kv.get("hand");
    worn = kv.get("worn");
    if (!hand.empty() && !inv.has(hand)) hand.clear();
    if (!worn.empty() && !inv.has(worn)) worn.clear();
    kitchenFridge.clear();
    for (auto& s : kv.getList("fridge")) kitchenFridge.push_back(strToInv(s));
    for (auto& s : kv.getList("placed")) {
        auto p = core::splitStr(s, '|');
        if (p.size() < 4) continue;
        std::vector<InvItem> fr;
        if (p.size() > 4 && !p[4].empty())
            for (auto& f : core::splitStr(p[4], ';')) {
                auto q = core::splitStr(f, ':');
                fr.push_back({q[0], q.size() > 1 ? atoi(q[1].c_str()) : 0});
            }
        placeFurniture(p[0], (float)atof(p[1].c_str()), (float)atof(p[2].c_str()), (float)atof(p[3].c_str()), true, &fr);
    }
    story.intro = kv.getInt("story.intro") != 0;
    story.notes = (int)kv.getInt("story.notes");
    story.at = kv.get("story.at");
    story.used = kv.getList("story.used");
    story.done = kv.getInt("story.done") != 0;
    granny.active = kv.getInt("granny.active") != 0;
    granny.wants = kv.getList("granny.wants");
    granny.reward = (int)kv.getInt("granny.reward");
    if (granny.active) {
        std::string list;
        for (size_t i = 0; i < granny.wants.size(); i++) list += (i ? ", " : "") + granny.wants[i];
        grannyQuestText = "Квест: " + list + " → " + std::to_string(granny.reward) + " грн";
    }
    // ---- v2 (absent in v1 saves: defaults)
    sv.battery = (float)kv.getFloat("sv.battery", 100);
    sv.filter = (float)kv.getFloat("sv.filter", 0);
    sv.rad = (float)kv.getFloat("sv.rad", 0);
    sv.bleeding = kv.getInt("sv.bleeding") != 0;
    flashOn = kv.getInt("flashOn", 1) != 0;
    prog.xp = (int)kv.getInt("prog.xp");
    prog.level = std::max(1, (int)kv.getInt("prog.level", 1));
    prog.perkPoints = (int)kv.getInt("prog.points");
    for (auto& p : kv.getList("prog.perks")) prog.perks.insert(p);
    prog.upFlash = (int)kv.getInt("prog.upFlash");
    prog.upBag = (int)kv.getInt("prog.upBag");
    prog.upMask = (int)kv.getInt("prog.upMask");
    inv.extra = prog.upBag * 3;
    for (auto& a : kv.getList("prog.ach")) prog.achievements.insert(a);
    for (auto& st : kv.getList("prog.stats")) {
        auto p = core::splitStr(st, '|');
        if (p.size() == 2) prog.stats[p[0]] = atoi(p[1].c_str());
    }
    prog.tutorial = (unsigned)kv.getInt("prog.tutorial");
    prog.day = std::max(1, (int)kv.getInt("prog.day", 1));
    contracts.clear();
    for (auto& cs : kv.getList("contracts")) {
        auto p = core::splitStr(cs, '|');
        if (p.size() < 9) continue;
        Contract c;
        c.kind = (ContractKind)atoi(p[0].c_str());
        c.item = p[1];
        c.need = atoi(p[2].c_str());
        c.have = atoi(p[3].c_str());
        c.shelter = atoi(p[4].c_str());
        c.reward = atoi(p[5].c_str());
        c.xp = atoi(p[6].c_str());
        c.accepted = atoi(p[7].c_str()) != 0;
        c.done = atoi(p[8].c_str()) != 0;
        contracts.push_back(c);
    }
    contractsDay = (int)kv.getInt("contracts.day");
    collectorWants = kv.get("collector.wants");
    collectorDay = (int)kv.getInt("collector.day");
    auto shs = kv.getList("shelters");
    for (size_t i = 0; i < shs.size() && i < shelters.size(); i++) {
        auto p = core::splitStr(shs[i], '|');
        if (p.size() < 3) continue;
        shelters[i].visited = atoi(p[0].c_str()) != 0;
        shelters[i].discovered = atoi(p[1].c_str()) != 0;
        shelters[i].searched = atoi(p[2].c_str());
    }
    story.vaultOpen = kv.getInt("story.vaultOpen") != 0;
    if (story.notes > 5) story.notes = 5;
    started = false;
    return true;
}

void Game::saveSettings() {
    core::KeyValueStore kv;
    kv.set("lang", language);
    kv.setInt("quality", quality);
    kv.setInt("hideHud", hideHud);
    kv.setInt("music.menu", core::audio::enabled(core::audio::Track::Menu));
    kv.setInt("music.run", core::audio::enabled(core::audio::Track::Run));
    kv.saveTo(core::savePath(kSettingsFile));
}

void Game::loadSettings() {
    core::KeyValueStore kv;
    if (!kv.loadFrom(core::savePath(kSettingsFile))) return;
    language = kv.get("lang", "ru");
    quality = (int)kv.getInt("quality", 1);
    hideHud = kv.getInt("hideHud") != 0;
    core::audio::setEnabled(core::audio::Track::Menu, kv.getInt("music.menu", 1) != 0);
    core::audio::setEnabled(core::audio::Track::Run, kv.getInt("music.run", 1) != 0);
}

}  // namespace game
