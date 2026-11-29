# src/game — gameplay (owner: Gameplay agent)

`Game` (game.h) owns all state; topics are split across files that implement parts of it.

| file | contents |
|---|---|
| `game.h/.cpp` | `Game` class (app delegate), lifecycle (`newGame`, `continueGame`, `startPlaying`, `buildWorld(seed)`), main `update`, common actions (`msg`, `tp` fade-teleport, `use`, `addItem/give/setHand/wearItem`, `gameOver/revive/penalty`), stats decay, hazards (welded hatch, flashlight wear). |
| `world.h/.cpp` | `World`: zones (`Zone`: bounds, 2D collision rects, floor y, kind Out/In/Dark, static `MeshSet`, lights), `Interactable` (box + hint + callback; ray-picked from the camera, 4.5 m), `Prop` (dynamic mesh instances, falling bars, crate lids). |
| `zone_builder.h/.cpp` | `ZoneBuilder` = original `bx/wl/ac/room` helpers on top of `models::MeshBuilder`. |
| `builders.h`, `city.cpp`, `interiors.cpp` | City layout (road, blocks, shops, yards, garages, lamps, cars) and interiors (БТА, LambARDd, Четверочка, Мебель, hospital, apartment, stairwell). Coordinates match the original. |
| `shelter.cpp` | Procedural shelters (5 per seed): surface hatch + 7 bars, rooms N/S of a corridor, room types with loot/FVU/generator/crates, descent/arrival, loot table. |
| `items.h/.cpp`, `inventory.h/.cpp` | Item database (prices, food values, conditions, bags, recipes, furniture) and the backpack. |
| `inventory_use.cpp`, `shops.cpp`, `furniture.cpp`, `crafting.cpp` | Backpack actions, buying/selling/repair/fridge, hammer furniture placement, workbench recipes. |
| `story.cpp` | «Позывной деда»: prologue → 5 notes in different shelters (notes 2–5 carry the digits of a 4-digit code) → blast door at the end of the most dangerous shelter (keypad) → hidden bunker «Объект-17» (zone `obj`) → grandfather's radio → epilogue (+1500 грн, best backpack, legendary artifact). |
| `survival.cpp` | Shelter tiers (danger 0–4 by distance from home) and hazards placed with a separate RNG (layouts unchanged): gas rooms (translucent cloud), radiation hotspots (leaking yellow barrel), flooded rooms (slow + noisy). Flashlight battery, gas-mask filter life, radiation dose, bleeding, regeneration, `damage()`, noise (stealth), footstep/drip/heartbeat sound hooks, quick actions `toggleLight/toggleMask/quickHeal`. |
| `creatures.cpp` | Rats: Idle → Alert (heard noise) → Chase (seen) → Flee (flashlight beam) state machine, bites with bleeding; «крысиный король» (tier ≥ 3) ignores light. Melee via «Действие» with crowbar / hammer / wrench (`hitRat`, `hitDigger`). Hostile digger uses noise/sight and loses a crouching player in the dark. |
| `progression.cpp/.h` | XP and levels, 7 perks, 15 achievements, statistics counters, tutorial tips (bitmask), HUD feedback (pickup feed, banners, xp pop), daily contracts on the stairwell notice board, the artifact collector in LambARDd (order of the day ×2), shelter discovery for the map, `buildExtras()` (board, collector, vault door). |
| `decals.cpp` | `placeDecals()`: tex decals as 1.5 cm-offset transparent cards, deterministic per seed — graffiti on garage backs, block end plinths, stairwell and some shelters; ГО posters by the shelter ladder, in tech rooms and the stairwell (+ ads on block walls); leaks/cracks/soot on shelter corridor walls and ceilings (more in dangerous shelters). Scenes `garages`, `blockend` show them. |
| `placeholders.h/.cpp` | Stand-in meshes built in src/game: rat, radiation barrel, gas cloud, flood plane, notice board, new items (batteries, bandage, anti-rad) and 12 artifacts. `gameItemModel()` prefers `models::itemModel()`. |
| `npc.cpp`, `car.cpp` | Pedestrians, grannies' food quest, police patrol, clerks, the other digger; drivable car. |
| `player.h/.cpp` | First-person movement/collision/crouch/jump/camera (yaw convention of three.js: forward = (-sin yaw, 0, -cos yaw)). |
| `daynight.cpp` | Time of day (480 s/day) → `gfx::LightEnv` (sun/moon, sky, fog, street lamps, flashlight spot). |
| `render.cpp` | Submits the current zone, props, people, car and the held item to `gfx::renderer()`. |
| `savegame.cpp` | Save/load (`digger_save.txt`) and settings (`digger_settings.txt`). |
| `scenes.cpp`, `autotest.cpp` | `--screenshot --scene …` setups and the `--autotest` script (50 checks, incl. gas/mask/filter, radiation, battery, rats & combat, bleeding, level/perk, workbench upgrade, contracts, collector, journal, vault keypad, finale, save v2). |
| `ui/` | `widgets` (buttons, theme), `hud` (stats + survival bars, noise meter, hazard pills, gas-mask lens / damage overlays, pickup feed, banners, tip card, hint with key badge, touch buttons incl. Журнал/Фонарь/Противогаз/Лечение), `panel` (generic item grid, rarity frames), `journal` (tabs: tasks, map — city with discovered shelters or the plan of the current shelter, skills, achievements), `keypad` (code lock), `story_ui`, `menu` (main/help/pause/settings/game over), `icons` (item icons rendered from models/placeholders). |

Item tables in `items.cpp`: new consumables (Батарейки, Бинт, Антирад), artifacts with rarity
(Обычный → Легендарный, `rollArtifact(u, tier, luck)`), workbench recipes incl. upgrades
(`Recipe::upgrade` = "flash" / "bag" / "mask"). Synthesized sound effects live in `core/sfx`
(`core::sfx::play(Id)`, works without an audio device and counts plays for tests).
Save format v2 adds survival, progression, contracts, collector and shelter flags (v1 saves load with defaults).

Screenshot scenes added: `gas`, `rats`, `radiation`, `journal`, `map`, `shelter_map`, `skills`,
`achievements`, `board`, `board_view`, `collector`, `collector_view`, `keypad`, `vault`, `levelup`.

Rules: callbacks stored in `Interactable::fn` must capture indices/ids, not pointers into
vectors (they may reallocate); `Game::use()` copies the callback before calling it.
All user-visible strings are Russian literals; translation happens when drawing.
