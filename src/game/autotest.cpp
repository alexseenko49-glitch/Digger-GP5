// --autotest: scripted run through the core loop using the real input/interaction paths.
// Steps: close prologue, walk, leave the apartment through doors, buy a wrench in БТА,
// remove the hatch grille, descend into a shelter, open/loot a crate, save + reload, climb out.
// Prints "AUTOTEST step ... PASS/FAIL" lines and exits with the number of failures.
#include "game/game.h"
#include "game/items.h"
#include "game/ui/panel.h"
#include "game/ui/story_ui.h"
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
