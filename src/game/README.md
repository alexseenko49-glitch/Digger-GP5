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
| `story.cpp` | «Позывной деда»: prologue → 3 notes in different shelters → epilogue (+500 грн, best backpack). |
| `npc.cpp`, `car.cpp` | Pedestrians, grannies' food quest, police patrol, clerks, the other digger; drivable car. |
| `player.h/.cpp` | First-person movement/collision/crouch/jump/camera (yaw convention of three.js: forward = (-sin yaw, 0, -cos yaw)). |
| `daynight.cpp` | Time of day (480 s/day) → `gfx::LightEnv` (sun/moon, sky, fog, street lamps, flashlight spot). |
| `render.cpp` | Submits the current zone, props, people, car and the held item to `gfx::renderer()`. |
| `savegame.cpp` | Save/load (`digger_save.txt`) and settings (`digger_settings.txt`). |
| `scenes.cpp`, `autotest.cpp` | `--screenshot --scene …` setups and the `--autotest` script. |
| `ui/` | `widgets` (buttons, theme), `hud` (stats, hint, toasts, compass, touch buttons), `panel` (generic item grid), `story_ui`, `menu` (main/help/pause/settings/game over), `icons` (item icons rendered from models). |

Rules: callbacks stored in `Interactable::fn` must capture indices/ids, not pointers into
vectors (they may reallocate); `Game::use()` copies the callback before calling it.
All user-visible strings are Russian literals; translation happens when drawing.
