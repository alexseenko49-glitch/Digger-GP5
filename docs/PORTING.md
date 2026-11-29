# Porting notes: three.js original → C++/raylib

Reference: `reference/original_game.html` (chunks in `reference/js/g0..g20.js`, `fx19.js`, `i18n-js.js`).

## Ported (recognisably the same game)

| original | native | notes |
|---|---|---|
| g1 core: scene, `bx/room/ac`, inventory with conditions, food, `person()`, `mask3()` gas masks, grannies' quest, other digger | `game/zone_builder`, `game/inventory`, `game/items`, `models/people.cpp`, `models/items.cpp`, `game/npc.cpp` | same prices/values/probabilities |
| g2 tools, hand, `env()`, `panel()`, buy/sell, `tp()`, street + panel blocks | `game/game.cpp`, `game/shops.cpp`, `game/ui/panel.cpp`, `game/city.cpp`, `models/buildings.cpp` | |
| g3 shops БТА / LambARDd / Четверочка / Мебель, item & furniture models, furniture placement with hammer, compass | `game/interiors.cpp`, `game/furniture.cpp`, `models/furniture.cpp`, HUD compass | |
| g4 conditions/repair, bags, fridge, save, jump/run, sky, trees, lamps, parked cars, interiors | `game/shops.cpp`, `game/savegame.cpp`, `game/player.cpp`, `gfx` sky | |
| g5 apartment, stairwell (stairs height function), crates, FVU/generator panels | `game/interiors.cpp`, `models/shelter_props.cpp`, `tex/signs.cpp` | apartment furnishing simplified |
| g6 shelter generator (rooms N/S of a corridor, 12 room types, FVU valve, generator + light switch, loot table, water tanks, med cabinet, kitchen shelf, radio, hermetic doors, toilets) | `game/shelter.cpp` | algorithm and probabilities kept |
| g7 city yards (playground, football, basketball, pond, garages, bus stops, bins), shelter placement, descent/arrival, controls, main loop, stats decay, hostile digger, welded hatch | `game/city.cpp`, `game/shelter.cpp`, `game/game.cpp`, `core/input` | |
| g8 day/night (480 s), pedestrians' gait, police patrol + arrest, hospital + revive, sitting on furniture, pause/settings menu | `game/daynight.cpp`, `game/npc.cpp`, `game/ui/menu.cpp` | |
| g14 main menu (city background, play/continue, how to play, language) | `game/ui/menu.cpp` | |
| g15 workbench + materials + 4 recipes | `game/crafting.cpp` | simplified UI (grid of recipes) |
| g16 drivable car | `game/car.cpp` | third-person camera, same physics constants |
| g17 story «Позывной деда» | `game/story.cpp`, `game/ui/story_ui.cpp` | full texts |
| i18n ru/uk/en | `core/i18n.cpp` + `assets/i18n/*.tsv` | same dictionaries + same substitution algorithm |
| aud-js music (menu/run) | `core/audio.cpp` | bunny track is loaded but unused |
| item icons `IMG` (ГП-5, ПДФ-6, ГП-7, ДП-6М) and apartment picture | `assets/icons/*.png` | other icons are rendered from 3D models |

## Skipped / simplified (candidates for the Graphics / Models / Gameplay agents)

* All "RTX" add-ons (g9–g13, g18, g20, fx19): reflections, sun glare, aged shelter decals, S.T.A.L.K.E.R.-style grading, realistic food models, pond waves. The basic renderer has no shadows yet (hook in `Renderer::endScene`).
* Intro video (`sp-src`) and the loading screen artwork.
* Bunnies in shelter toilets (g6) — model/dance not ported (music track is extracted).
* Phone item with gallery video, cheat menu (Fly/Noclip), military NPCs in shelters with shooting, the «Wiapon» weapon shop and ammo (g15/g16).
* Second floor / escalators / pharmacy / food court of the ТЦ «Четверочка» mall (g12): a single-room grocery is used, as in the base game.
* Bus at 17:25 and the clock in БТА (g13); only the bus-stop timetable sign remains.
* «Beautiful city» decoration pass (g14: lawns, paving patterns, balconies variety, hedges, skyline): partly (balconies, skyline silhouettes).
* Falling wardrobe hazard (wfall), radiation counter display (the item exists, no readout), picture upload for the «Картина» furniture.
* Keyboard remapping (dg-keys), fullscreen button, HUD hide-all mode is a simple toggle.
* Multiple save slots (one slot + autosave every 30 s and on key events).
* Sitting animations (the camera just moves onto the seat).

## Vendored raylib patches (third_party/raylib)

1. `src/platforms/rcore_android.c`: request an EGL context with `EGL_CONTEXT_CLIENT_VERSION 3` when built for GLES 3.0 (upstream always asks for 2).
2. `src/rlgl.h` (`rlActiveDrawBuffers`): `glDrawBuffersEXT` → core `glDrawBuffers` for GLES 3.0 (the EXT symbol is not exported by every libGLESv2, which broke linking).

Removed from the raylib checkout: `.git`, `examples`, `projects`, `logo`, `parser`, `tools`, `.github`.

## Android risks / things to verify on a device

* The APK could not be built in this container (no Android SDK; dl.google.com blocked). The Gradle/CMake setup was written carefully and the native code was compiled and run on desktop against **OpenGL ES 3.0 / GLSL ES 300** (`-DDIGGER_DESKTOP_GLES=ON`, Mesa) to validate the shader dialect and the ES3 raylib path.
* Linking: `-u ANativeActivity_onCreate` keeps the glue entry point; libs: android, log, EGL, GLESv3, GLESv2, OpenSLES.
* Asset paths on Android are relative to the APK assets root (`music/menu.mp3`); saves go to `internalDataPath` via raylib's `fopen("w")` mapping.
* Performance: city zone ≈ 45k triangles in ~28 draw calls, shelters ≈ 10k; offscreen render target scaled 0.6/0.8/1.0 by the quality setting (default 0.8).
