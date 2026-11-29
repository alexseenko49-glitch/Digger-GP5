// core/platform.h — platform abstraction (Android vs desktop): asset/save paths, UI scale.
#pragma once
#include <string>

namespace core {

constexpr bool kAndroid =
#if defined(DIGGER_ANDROID)
    true;
#else
    false;
#endif

// Path to a bundled asset, given relative to the assets/ folder ("music/menu.mp3").
// Desktop: "<exe dir>/assets/<rel>". Android: "<rel>" (read from the APK by raylib's AAssetManager fopen hook).
std::string assetPath(const std::string& rel);

// Path to a writable file (save game, settings).
// Desktop: $DIGGER_SAVE_DIR or ~/.local/share/digger-gp5/<file>; overridable with setSaveDir().
// Android: "<file>" — raylib maps fopen("w") to the app's internalDataPath.
std::string savePath(const std::string& file);
void setSaveDir(const std::string& dir);

// Call once after InitWindow (sets working dir on desktop, creates save dir).
void platformInit();

// UI scale factor: 1.0 at 720 px screen height.
float uiScale();

// Show touch controls (always on Android; desktop: --touch flag).
bool touchUI();
void setTouchUI(bool on);

}  // namespace core
