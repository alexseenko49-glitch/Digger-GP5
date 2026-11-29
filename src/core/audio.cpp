#include "core/audio.h"
#include "core/platform.h"
#include "core/sfx.h"
#include "core/log.h"
#include "raylib.h"
#include <algorithm>

namespace core::audio {

struct Slot {
    const char* file;
    float maxVol;
    float fadeIn, fadeOut;   // seconds
    Music music{};
    unsigned char* data = nullptr;
    bool loaded = false;
    bool enabled = true;
    float vol = 0;
    bool want = false;
};

static Slot g_slots[(int)Track::Count] = {
    {"music/menu.mp3", 0.5f, 0.4f, 0.8f},
    {"music/run.mp3", 0.55f, 4.0f, 2.2f},
    {"music/bunny.mp3", 1.0f, 0.1f, 0.3f},
};
static bool g_ready = false, g_menu = true, g_run = false, g_bunny = false;

void init() {
    InitAudioDevice();
    g_ready = IsAudioDeviceReady();
    if (!g_ready) { LOGW("audio: no device"); return; }
    for (auto& s : g_slots) {
        int size = 0;
        s.data = LoadFileData(assetPath(s.file).c_str(), &size);
        if (!s.data) continue;
        s.music = LoadMusicStreamFromMemory(".mp3", s.data, size);
        s.loaded = IsMusicValid(s.music);
        if (s.loaded) {
            s.music.looping = true;
            SetMusicVolume(s.music, 0);
        }
    }
    g_slots[(int)Track::Bunny].music.looping = true;
    sfx::init();
}

void shutdown() {
    if (!g_ready) return;
    sfx::shutdown();
    for (auto& s : g_slots) {
        if (s.loaded) UnloadMusicStream(s.music);
        if (s.data) UnloadFileData(s.data);
        s.loaded = false;
        s.data = nullptr;
    }
    CloseAudioDevice();
    g_ready = false;
}

void update(float dt) {
    if (!g_ready) return;
    g_slots[0].want = g_menu;
    g_slots[1].want = !g_menu && g_run;
    g_slots[2].want = !g_menu && g_bunny;
    for (auto& s : g_slots) {
        if (!s.loaded) continue;
        bool want = s.want && s.enabled;
        float target = want ? s.maxVol : 0.f;
        float rate = s.maxVol / std::max(0.05f, want ? s.fadeIn : s.fadeOut);
        if (s.vol < target) s.vol = std::min(target, s.vol + rate * dt);
        else s.vol = std::max(target, s.vol - rate * dt);
        bool playing = IsMusicStreamPlaying(s.music);
        if (s.vol > 0.001f && !playing) PlayMusicStream(s.music);
        if (s.vol <= 0.001f && playing && !want) PauseMusicStream(s.music);
        if (IsMusicStreamPlaying(s.music)) {
            SetMusicVolume(s.music, s.vol);
            UpdateMusicStream(s.music);
        }
    }
}

void setInMenu(bool m) { g_menu = m; }
void setRunning(bool r) { g_run = r; }
void setBunny(bool b) { g_bunny = b; }
bool enabled(Track t) { return g_slots[(int)t].enabled; }
void setEnabled(Track t, bool on) { g_slots[(int)t].enabled = on; }
void setMasterVolume(float v) { if (g_ready) SetMasterVolume(v); }

}  // namespace core::audio
