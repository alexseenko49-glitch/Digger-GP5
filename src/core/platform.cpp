#include "core/platform.h"
#include "core/log.h"
#include "raylib.h"
#include <cstdlib>

namespace core {

static std::string g_saveDir;
static bool g_touch = kAndroid;

std::string assetPath(const std::string& rel) {
    if (kAndroid) return rel;
    return std::string(GetApplicationDirectory()) + "assets/" + rel;
}

void setSaveDir(const std::string& dir) {
    g_saveDir = dir;
    if (!g_saveDir.empty() && g_saveDir.back() != '/') g_saveDir += '/';
    if (!kAndroid && !g_saveDir.empty() && !DirectoryExists(g_saveDir.c_str())) MakeDirectory(g_saveDir.c_str());
}

std::string savePath(const std::string& file) {
    if (kAndroid) return file;
    return g_saveDir + file;
}

void platformInit() {
    if (kAndroid) return;
    if (g_saveDir.empty()) {
        const char* env = getenv("DIGGER_SAVE_DIR");
        if (env && *env) setSaveDir(env);
        else {
            const char* home = getenv("HOME");
            std::string base = home ? std::string(home) + "/.local/share" : std::string(".");
            if (!DirectoryExists(base.c_str())) MakeDirectory(base.c_str());
            setSaveDir(base + "/digger-gp5");
        }
    }
    LOGI("DIGGER: save dir = %s", g_saveDir.c_str());
}

float uiScale() {
    int h = GetScreenHeight();
    if (h <= 0) return 1.0f;
    return h / 720.0f;
}

bool touchUI() { return g_touch; }
void setTouchUI(bool on) { g_touch = on; }

}  // namespace core
