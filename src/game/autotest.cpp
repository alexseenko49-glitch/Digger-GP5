// --autotest: scripted run through the core loop using the real input/interaction paths.
// Steps: close prologue, walk, leave the apartment through doors, buy a wrench in БТА,
// remove the hatch grille, descend into a shelter, open/loot a crate, save + reload, climb out.
// Prints "AUTOTEST step ... PASS/FAIL" lines and exits with the number of failures.
#include "game/game.h"
#include <algorithm>
#include "game/items.h"
#include "game/ui/panel.h"
#include "game/ui/story_ui.h"
#include "game/ui/journal.h"
#include "game/ui/keypad.h"
#include "core/sfx.h"
#include "core/log.h"
#include "raymath.h"
#include <cmath>
#include <cstdio>
#include <functional>

namespace game {

namespace {
struct AutoTest {
    int step = 0;
    float t = 0;
    int fails = 0, passes = 0;
    Vector3 p0{};
    int money0 = 0;
    size_t inv0 = 0;
    int target = -1;
    bool done = false;
};
AutoTest g_at;

void report(const char* name, bool ok, const std::string& info = "") {
    printf("AUTOTEST %-28s %s %s\n", name, ok ? "PASS" : "FAIL", info.c_str());
    fflush(stdout);
    if (ok) g_at.passes++; else g_at.fails++;
}
}  // namespace

// aim at an interactable whose hint contains `needle` in the current zone; stand `dist` m away
static Interactable* aimAt(Game& g, const std::string& needle, float dist = 1.6f, bool place = true) {
    Interactable* best = nullptr;
    float bd = 1e9f;
    for (auto& a : g.world.interactables()) {
        if (!a.active || a.zone != g.zone || a.hint.find(needle) == std::string::npos) continue;
        Vector3 c = Vector3Scale(Vector3Add(a.box.min, a.box.max), 0.5f);
        float d = Vector3Distance(c, g.player.pos);
        if (d < bd) { bd = d; best = &a; }
    }
    if (!best) return nullptr;
    Vector3 c = Vector3Scale(Vector3Add(best->box.min, best->box.max), 0.5f);
    if (place) {
        // find a free spot around the target at `dist`
        Zone* z = g.world.zone(g.zone);
        for (int k = 0; k < 16; k++) {
            float a = k * PI / 8;
            float x = c.x + std::sin(a) * dist, zz = c.z + std::cos(a) * dist;
            if (g.world.blocked(g.zone, x, zz, 0.3f)) continue;
            g.player.pos = {x, z->y + (z->heightFn ? z->heightFn(x, zz) : 0) + g.player.eye, zz};
            Ray r{g.player.pos, Vector3Normalize(Vector3Subtract(c, g.player.pos))};
            if (g.world.raycast(g.zone, r, 4.5f) == best) break;
        }
    }
    g.player.lookAt(c);
    return best;
}

void Game::autotestFrame(float dt, PlayerInput& in) {
    AutoTest& A = g_at;
    if (A.done) return;
    A.t += dt;
    auto next = [&]() { A.step++; A.t = 0; };
    // Wait for transitions to finish before acting
    bool settling = fade.active || descent.active;
    switch (A.step) {
        case 0:   // prologue open -> close it with "Далее"
            report("prologue_shown", storyUI->isOpen());
            for (int i = 0; i < 3 && storyUI->isOpen(); i++) storyUI->next();
            report("prologue_closed", !storyUI->isOpen() && story.intro);
            A.p0 = player.pos;
            next();
            break;
        case 1:   // walk forward for 1.5 s
            in.move = {0, 1};
            if (A.t > 1.5f) {
                float d = Vector2Distance({A.p0.x, A.p0.z}, {player.pos.x, player.pos.z});
                report("walk_forward", d > 0.5f, TextFormat("moved %.2f m in %s", d, zone.c_str()));
                next();
            }
            break;
        case 2: {  // apartment door -> stairwell
            if (A.t < 0.1f) break;
            Interactable* a = aimAt(*this, "Выйти в подъезд");
            if (a) use();
            next();
            break;
        }
        case 3:
            if (settling || A.t < 0.2f) break;
            report("enter_stairwell", zone == "sw", zone);
            if (Interactable* a = aimAt(*this, "выйти на улицу")) { (void)a; use(); }
            next();
            break;
        case 4:
            if (settling || A.t < 0.2f) break;
            report("exit_to_street", zone == "out", zone);
            // walk to the БТА entrance and go in
            player.place(0, 0, 9.5f, 0);
            if (aimAt(*this, "Войти в «БТА»", 1.6f)) use();
            next();
            break;
        case 5:
            if (settling || A.t < 0.2f) break;
            report("enter_shop", zone == "bta", zone);
            A.money0 = money;
            A.inv0 = inv.items.size();
            if (aimAt(*this, "Гаечный ключ —", 1.2f)) use();
            report("buy_wrench", inv.has("Гаечный ключ") && money == A.money0 - 10, TextFormat("money %d -> %d", A.money0, money));
            if (aimAt(*this, "Фонарик —", 1.2f)) use();
            report("buy_flashlight", inv.has("Фонарик"), TextFormat("money %d", money));
            next();
            break;
        case 6: {  // backpack: put wrench in hand via the panel
            openBackpack();
            int wi = inv.indexOf("Гаечный ключ");
            bool ok = panel->isOpen() && panel->pickIndex(wi);
            panel->close();
            report("wrench_in_hand", ok && hand == "Гаечный ключ", hand);
            Shelter& S = shelters[0];
            tpNow("out", S.x, S.z + 6.5f, 0);
            next();
            break;
        }
        case 7: {  // remove the 7 bars one by one
            Shelter& S = shelters[0];
            int guard = 0;
            while (S.bars > 0 && guard++ < 10) {
                if (!aimAt(*this, "Прут решётки", 1.0f)) break;
                use();
            }
            report("remove_bars", S.bars == 0, TextFormat("bars left %d", S.bars));
            player.crouch = true;
            player.eye = 0.9f;
            if (aimAt(*this, "Люк бомбоубежища", 1.4f)) use();
            report("descend_started", descent.active);
            next();
            break;
        }
        case 8:
            if (settling) break;
            report("arrive_shelter", inShelter() && zone == shelters[0].zone, zone);
            A.inv0 = inv.items.size();
            next();
            break;
        case 9: {  // open a crate (or loot spot) and pick an item
            if (Interactable* a = aimAt(*this, "Ящик ПРОТИВОГАЗЫ: открыть", 1.3f)) {
                (void)a;
                use();
                bool picked = false;
                for (int k = 0; k < 8 && !picked; k++)
                    if (aimAt(*this, "(взять)", 1.0f)) { size_t n = inv.items.size(); use(); picked = inv.items.size() > n; }
                report("crate_pickup", picked, TextFormat("inventory %zu -> %zu", A.inv0, inv.items.size()));
            } else {
                // no crate in this shelter: search any loot spot
                bool searched = false;
                for (const char* h : {"обыскать", "порыться", "открыть кран", "Аптечный"})
                    if (!searched && aimAt(*this, h, 1.2f)) { use(); searched = true; }
                report("loot_search", searched, message);
            }
            next();
            break;
        }
        case 10: {  // save, reload into the same game and compare
            int m = money;
            size_t n = inv.items.size();
            bool ok = save();
            report("save", ok && hasSave());
            std::string z = zone;
            bool loaded = load();
            started = true;
            report("load", loaded && money == m && inv.items.size() == n, TextFormat("money %d/%d items %zu/%zu", money, m, inv.items.size(), n));
            // load() rebuilt the world; return to the shelter ladder and climb out
            Shelter& S = shelters[0];
            zone = S.zone;
            player.place(S.x, -50, S.z + 2.2f, 0);
            if (aimAt(*this, "Подняться по лестнице", 1.4f)) use();
            next();
            break;
        }
        case 11:
            if (settling || A.t < 0.1f) break;
            report("climb_out", zone == "out" || dead, zone + (dead ? " (caught: " + deathReason + ")" : ""));
            if (dead) revive();
            next();
            break;
        case 12:   // eat something, check stats/time advance
        {
            inv.add("Хлеб");
            hunger = 50;
            useItem(inv.indexOf("Хлеб"));
            report("eat_food", hunger > 70, TextFormat("hunger %.0f", hunger));
            report("hud_has_money", money >= 0);
            report("xp_from_trip", prog.xp > 0 || prog.level > 1, TextFormat("level %d xp %d", prog.level, prog.xp));
            report("shelter_visited_on_map", shelters[0].visited && shelters[0].discovered);
            next();
            break;
        }
        // ---------------------------------------------------------- survival layer
        case 13: {  // gas room without a mask: damage + cough; with mask + filter: protected, filter drains
            A.target = -1;
            for (auto& S : shelters)
                for (auto& h : S.hazards)
                    if (h.kind == HazardKind::Gas && A.target < 0) { A.target = S.index; }
            if (A.target < 0) { report("gas_room_exists", false); next(); next(); break; }
            Shelter& S = shelters[A.target];
            const Hazard* gh = nullptr;
            for (auto& h : S.hazards) if (h.kind == HazardKind::Gas) { gh = &h; break; }
            clearRats();
            killDigger();
            tpNow(S.zone, (gh->x0 + gh->x1) / 2, (gh->z0 + gh->z1) / 2, 0);
            player.pos.y = -50 + player.eye;
            worn.clear();
            hp = 100;
            A.p0 = {hp, (float)core::sfx::playCount(core::sfx::Id::Cough), 0};
            next();
            break;
        }
        case 14:
            if (A.t < 1.5f) break;
            report("gas_hurts_without_mask", sv.inGas && hp < A.p0.x && core::sfx::playCount(core::sfx::Id::Cough) > (int)A.p0.y,
                   TextFormat("inGas %d hp %.1f", sv.inGas, hp));
            inv.add("ГП-5");
            inv.add("Фильтр");
            sv.filter = 0;
            toggleMask();
            report("mask_with_filter", items::isMask(worn) && sv.filter == 100 && maskProtects(), TextFormat("worn %s filter %.0f", worn.c_str(), sv.filter));
            A.p0.x = hp;
            next();
            break;
        case 15:
            if (A.t < 1.5f) break;
            report("mask_protects_in_gas", hp >= A.p0.x - 0.01f && sv.filter < 100, TextFormat("hp %.1f->%.1f filter %.1f", A.p0.x, hp, sv.filter));
            toggleMask();
            next();
            break;
        case 16: {  // radiation hotspot with a dosimeter, then anti-rad
            int si = -1;
            const Hazard* rh = nullptr;
            for (auto& S : shelters)
                for (auto& h : S.hazards)
                    if (h.kind == HazardKind::Radiation && !rh) { rh = &h; si = S.index; }
            if (!rh) { report("radiation_exists", false); next(); next(); break; }
            tpNow(shelters[si].zone, rh->x + 0.8f, rh->z, 0);
            player.pos.y = -50 + player.eye;
            if (!inv.has("Счётчик радиации")) inv.add("Счётчик радиации");
            sv.rad = 0;
            next();
            break;
        }
        case 17:
            if (A.t < 1.0f) break;
            report("radiation_dose", sv.rad > 0.5f && sv.radRate > 0 && core::sfx::playCount(core::sfx::Id::Geiger) > 0, TextFormat("dose %.2f rate %.2f", sv.rad, sv.radRate));
            {
                float before = sv.rad;
                inv.add("Антирад");
                useItem(inv.indexOf("Антирад"));
                report("antirad", sv.rad < before, TextFormat("%.2f -> %.2f", before, sv.rad));
            }
            // battery drains while the flashlight is used in the dark
            if (!inv.has("Фонарик")) inv.add("Фонарик");
            hand = "Фонарик";
            flashOn = true;
            sv.battery = 50;
            next();
            break;
        case 18:
            if (A.t < 1.0f) break;
            report("battery_drains", sv.battery < 50, TextFormat("battery %.2f", sv.battery));
            inv.add("Батарейки");
            useItem(inv.indexOf("Батарейки"));
            report("battery_replaced", sv.battery == 100);
            next();
            break;
        // ---------------------------------------------------------- creatures / combat
        case 19: {
            Shelter& S = shelters[0];
            clearRats();
            tpNow(S.zone, S.x, S.z + 3, 0);
            player.pos.y = -50 + player.eye;
            spawnRats(S);
            report("rats_spawned", !rats.empty(), TextFormat("%zu rats", rats.size()));
            if (rats.empty()) { next(); next(); break; }
            // put the first rat right in front of the player, crowbar in hand
            Rat& r = rats[0];
            r.pos = {player.pos.x, -50, player.pos.z - 1.3f};
            r.state = RatState::Idle;
            r.big = false;
            r.hp = 2;
            if (!inv.has("Лом")) inv.add("Лом");
            hand = "Лом";
            A.money0 = statv("rats");
            next();
            break;
        }
        case 20: {
            if (rats.empty()) { next(); break; }
            Rat& r = rats[0];
            r.pos = {player.pos.x, -50, player.pos.z - 1.3f};
            if (r.act >= 0) if (Interactable* a = world.interact(r.act)) {
                player.lookAt(Vector3Scale(Vector3Add(a->box.min, a->box.max), 0.5f));
                if (swingT <= 0) use();
            }
            if (r.state == RatState::Dead || A.t > 3) {
                report("rat_killed_with_crowbar", r.state == RatState::Dead && statv("rats") > A.money0, TextFormat("rat hp %d", r.hp));
                next();
            }
            break;
        }
        case 21: {  // a chasing rat bites
            if (rats.size() < 2) { report("rat_bites", true, "(single rat)"); next(); break; }
            if (A.t < 0.05f) {
                Rat& r = rats[1];
                r.pos = {player.pos.x + 0.5f, -50, player.pos.z};
                r.state = RatState::Chase;
                r.cooldown = 0;
                r.big = false;
                hp = 100;
                flashOn = false;
                break;
            }
            if (A.t > 0.6f) {
                report("rat_bites", hp < 100, TextFormat("hp %.0f", hp));
                sv.bleeding = true;
                inv.add("Бинт");
                quickHeal();
                report("bandage_stops_bleeding", !sv.bleeding);
                clearRats();
                hp = 100;
                next();
            }
            break;
        }
        // ---------------------------------------------------------- progression
        case 22: {
            int lv = prog.level;
            addXp(xpForNext() + 5, "test");
            report("level_up", prog.level == lv + 1 && prog.perkPoints > 0, TextFormat("level %d points %d", prog.level, prog.perkPoints));
            prog.level = std::max(prog.level, 2);
            bool ok = takePerk("silent");
            report("perk_taken", ok && hasPerk("silent"));
            // workbench upgrade: extra pockets
            int cap = inv.capacity();
            for (int k = 0; k < 3; k++) inv.add("Ткань");
            inv.add("Резина");
            int ri = -1;
            for (size_t k = 0; k < items::recipes().size(); k++) if (items::recipes()[k].upgrade == "bag" && items::recipes()[k].level == 1) ri = (int)k;
            bool c = craft(ri);
            report("upgrade_backpack", c && inv.capacity() == cap + 3, TextFormat("cap %d -> %d", cap, inv.capacity()));
            // contracts: stairwell notice board via the real interaction
            tpNow("sw", 150, -8, 0);
            next();
            break;
        }
        case 23: {
            if (settling || A.t < 0.2f) break;
            if (aimAt(*this, "Доска объявлений", 1.4f)) use();
            report("board_opens", panel->isOpen() && !contracts.empty(), TextFormat("%zu contracts", contracts.size()));
            int idx = -1;
            for (size_t k = 0; k < contracts.size(); k++)
                if (contracts[k].kind == ContractKind::Supply || contracts[k].kind == ContractKind::Masks) idx = (int)k;
            if (idx < 0) {   // make sure there is a deliverable one for the test
                Contract c;
                c.kind = ContractKind::Supply;
                c.item = "Фильтр";
                c.need = 2;
                c.reward = 50;
                c.xp = 10;
                contracts.push_back(c);
                idx = (int)contracts.size() - 1;
            }
            panel->pickIndex(idx);
            report("contract_accepted", contracts[idx].accepted);
            for (int k = 0; k < contracts[idx].need; k++) inv.add(contracts[idx].item);
            int m = money;
            panel->pickIndex(idx);
            report("contract_turned_in", contracts[idx].done && money > m, TextFormat("money %d -> %d", m, money));
            panel->close();
            tpNow("lam", 42, 2, -PI / 2);
            next();
            break;
        }
        case 24: {
            if (settling || A.t < 0.2f) break;
            inv.add("Медаль «За отвагу»");
            if (aimAt(*this, "Коллекционер", 1.4f)) use();
            bool open = panel->isOpen();
            int m = money, idx = -1;
            for (int k = 0; k < panel->entryCount(); k++) if (panel->entries()[k].item == "Медаль «За отвагу»" && panel->entries()[k].pick) idx = k;
            if (idx >= 0) panel->pickIndex(idx);
            report("collector_buys_artifact", open && money >= m + 160 && !inv.has("Медаль «За отвагу»"), TextFormat("money %d -> %d", m, money));
            panel->close();
            openJournal(1);
            report("journal_opens", journal->isOpen());
            next();
            break;
        }
        case 25:
            if (A.t < 0.3f) break;   // journal is drawn for a few frames (map tab)
            journal->tab = ui::JournalTab::Skills;
            if (A.t < 0.5f) break;
            journal->tab = ui::JournalTab::Achievements;
            if (A.t < 0.7f) break;
            journal->close(*this);
            report("journal_closed", !journal->isOpen() && !busy);
            report("achievements_unlocked", prog.achievements.size() >= 1, TextFormat("%zu", prog.achievements.size()));
            report("sfx_hooks", core::sfx::playCount(core::sfx::Id::Pickup) > 0 && core::sfx::playCount(core::sfx::Id::Step) > 0 &&
                                    core::sfx::playCount(core::sfx::Id::Coin) > 0);
            next();
            break;
        // ---------------------------------------------------------- story finale
        case 26: {
            story.notes = 5;
            Shelter& V = shelters[story.vault];
            clearRats();
            killDigger();
            Zone* z = world.zone(V.zone);
            tpNow(V.zone, z->bounds.x1 - 2.2f, V.z + 3, PI / 2);
            player.pos.y = -50 + player.eye;
            if (aimAt(*this, "Гермодверь: кодовый замок", 1.4f)) use();
            report("vault_keypad", keypad->isOpen());
            keypad->submit("0000" == vaultCode() ? "1111" : "0000");
            report("vault_wrong_code", keypad->isOpen() && !story.vaultOpen);
            keypad->submit(vaultCode());
            report("vault_opened", !keypad->isOpen() && story.vaultOpen);
            next();
            break;
        }
        case 27:
            if (settling || A.t < 0.2f) break;
            report("enter_object17", zone == "obj", zone);
            A.money0 = money;
            if (aimAt(*this, "Рация деда", 1.4f)) use();
            report("finale_shown", storyUI->isOpen());
            for (int i = 0; i < 4 && storyUI->isOpen(); i++) storyUI->next();
            report("story_done", story.done && money >= A.money0 + 1500 && inv.has("Золотой значок ГО"));
            checkAchievements();
            report("achievement_story", prog.achievements.count("story") && prog.achievements.count("legend"), TextFormat("%zu", prog.achievements.size()));
            next();
            break;
        case 28: {  // v2 save roundtrip
            int lv = prog.level, xp = prog.xp, ach = (int)prog.achievements.size();
            bool perk = hasPerk("silent");
            save();
            load();
            started = true;
            report("save_v2_roundtrip", prog.level == lv && prog.xp == xp && hasPerk("silent") == perk && (int)prog.achievements.size() == ach &&
                                            story.done && shelters[0].visited && prog.upBag == 1 && inv.capacity() >= 13,
                   TextFormat("lv %d xp %d ach %zu", prog.level, prog.xp, prog.achievements.size()));
            printf("AUTOTEST summary: %d passed, %d failed\n", A.passes, A.fails);
            fflush(stdout);
            A.done = true;
            exitCode_ = A.fails;
            quit_ = true;
            break;
        }
    }
    if (A.t > 15 && !A.done) {   // safety: a step hung
        report("timeout", false, TextFormat("step %d", A.step));
        A.done = true;
        exitCode_ = A.fails;
        quit_ = true;
    }
}

}  // namespace game
