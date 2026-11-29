# src/core — platform layer (owner: Code Rewrite agent)

| file | API |
|---|---|
| `app.h/.cpp` | `AppOptions` (CLI: `--screenshot --scene --time --frames --autotest --touch --seed --width --height --save-dir --lang`), `AppDelegate` (init/frame/shutdown), `runApp()` — window, main loop (fixed dt 1/30 in headless modes), screenshot capture via `LoadImageFromScreen` before `EndDrawing`. |
| `platform.h/.cpp` | `kAndroid`, `assetPath(rel)` (desktop: `<exe dir>/assets/rel`, Android: `rel` from the APK), `savePath(file)` (desktop: `$DIGGER_SAVE_DIR` or `~/.local/share/digger-gp5`, Android: internal storage), `uiScale()` (screen height / 720), `touchUI()`. |
| `input.h/.cpp` | Multi-touch/mouse pointers per frame, `pressedIn/tappedIn/downIn(rect)` for UI, `touchControls()` → virtual stick (left 45 % of the screen), look drag, tap; desktop mouse-look with `setCursorLocked()`. |
| `i18n.h/.cpp` | `tr(ru)` — Russian source strings translated to uk/en with the original game's dictionaries (`assets/i18n/*.tsv`) using its exact algorithm (longest key first, no partial Cyrillic words). |
| `assets.h/.cpp` | DejaVu Sans regular/bold atlases with Latin + Cyrillic + punctuation; `drawText/drawTextCentered/measureText/wrapText/drawTextWrapped` (translate automatically); `imageTexture(rel)`. |
| `audio.h/.cpp` | Music tracks from the original (menu, run, bunny) loaded from memory (works from the APK), fades, user toggles. |
| `save.h/.cpp` | `KeyValueStore` text format (key=value, lists as numbered keys) on top of raylib `SaveFileData/LoadFileData`. |
| `log.h` | `LOGI/LOGW/LOGE`. |
