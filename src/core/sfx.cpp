#include "core/sfx.h"
#include "core/log.h"
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace core::sfx {

static constexpr int kRate = 22050;
static constexpr int kAliases = 3;
static constexpr float kTau = 6.2831853f;

struct Slot {
    Sound base{};
    Sound alias[kAliases]{};
    bool ok = false;
    int next = 0;
};
static Slot g_slots[(int)Id::Count];
static int g_counts[(int)Id::Count] = {};
static bool g_ready = false;

// ------------------------------------------------------------------ synthesis helpers
namespace {
unsigned g_noise = 22222u;
float noise() {
    g_noise = g_noise * 1664525u + 1013904223u;
    return ((g_noise >> 9) & 0x7fff) / 16383.5f - 1.0f;
}
struct Buf {
    std::vector<float> s;
    explicit Buf(float seconds) : s((size_t)(seconds * kRate), 0.0f) {}
    float t(size_t i) const { return (float)i / kRate; }
    size_t n() const { return s.size(); }
};
float env(float t, float attack, float decay) {   // attack then exponential decay
    if (t < attack) return t / std::max(attack, 1e-4f);
    return std::exp(-(t - attack) / std::max(decay, 1e-4f));
}
// one-pole low-pass in place
void lowpass(Buf& b, float cutoff) {
    float a = 1 - std::exp(-kTau * cutoff / kRate), y = 0;
    for (auto& v : b.s) { y += a * (v - y); v = y; }
}
void highpass(Buf& b, float cutoff) {
    float a = 1 - std::exp(-kTau * cutoff / kRate), y = 0;
    for (auto& v : b.s) { y += a * (v - y); v = v - y; }
}
void normalize(Buf& b, float peak) {
    float m = 1e-6f;
    for (float v : b.s) m = std::max(m, std::fabs(v));
    for (auto& v : b.s) v = v / m * peak;
}
void tone(Buf& b, float start, float dur, float f0, float f1, float vol, float decay, bool square = false) {
    size_t a = (size_t)(start * kRate), e = std::min(b.n(), (size_t)((start + dur) * kRate));
    float ph = 0;
    for (size_t i = a; i < e; i++) {
        float lt = (float)(i - a) / kRate, k = lt / std::max(dur, 1e-4f);
        float f = f0 + (f1 - f0) * k;
        ph += kTau * f / kRate;
        float w = square ? (std::sin(ph) > 0 ? 0.6f : -0.6f) : std::sin(ph);
        b.s[i] += w * vol * env(lt, 0.004f, decay) * std::min(1.0f, (dur - lt) * 60);
    }
}
void noiseBurst(Buf& b, float start, float dur, float vol, float attack, float decay) {
    size_t a = (size_t)(start * kRate), e = std::min(b.n(), (size_t)((start + dur) * kRate));
    for (size_t i = a; i < e; i++) {
        float lt = (float)(i - a) / kRate;
        b.s[i] += noise() * vol * env(lt, attack, decay);
    }
}

Buf make(Id id) {
    switch (id) {
        case Id::Step: {
            Buf b(0.16f);
            noiseBurst(b, 0, 0.16f, 1, 0.003f, 0.03f);
            lowpass(b, 900);
            tone(b, 0, 0.08f, 120, 70, 0.5f, 0.03f);
            normalize(b, 0.55f);
            return b;
        }
        case Id::StepWet: {
            Buf b(0.35f);
            noiseBurst(b, 0, 0.35f, 1, 0.01f, 0.09f);
            highpass(b, 500);
            lowpass(b, 3500);
            for (int k = 0; k < 4; k++) tone(b, 0.04f + k * 0.05f, 0.05f, 900 + k * 260.0f, 1500 + k * 300.0f, 0.15f, 0.02f);
            normalize(b, 0.5f);
            return b;
        }
        case Id::Pickup: {
            Buf b(0.22f);
            tone(b, 0, 0.09f, 660, 880, 0.5f, 0.06f);
            tone(b, 0.07f, 0.14f, 990, 1320, 0.45f, 0.07f);
            normalize(b, 0.5f);
            return b;
        }
        case Id::Coin: {
            Buf b(0.4f);
            tone(b, 0, 0.08f, 1568, 1568, 0.5f, 0.05f, true);
            tone(b, 0.07f, 0.33f, 2093, 2093, 0.5f, 0.12f, true);
            lowpass(b, 5000);
            normalize(b, 0.4f);
            return b;
        }
        case Id::Hit: {
            Buf b(0.25f);
            noiseBurst(b, 0, 0.25f, 1, 0.001f, 0.04f);
            lowpass(b, 1400);
            tone(b, 0, 0.18f, 160, 55, 0.9f, 0.06f);
            normalize(b, 0.8f);
            return b;
        }
        case Id::Hurt: {
            Buf b(0.35f);
            tone(b, 0, 0.35f, 220, 90, 0.8f, 0.12f, true);
            noiseBurst(b, 0, 0.2f, 0.4f, 0.002f, 0.05f);
            lowpass(b, 1200);
            normalize(b, 0.7f);
            return b;
        }
        case Id::Squeak: {
            Buf b(0.3f);
            tone(b, 0, 0.09f, 2600, 3600, 0.5f, 0.05f);
            tone(b, 0.12f, 0.12f, 3000, 2200, 0.45f, 0.06f);
            normalize(b, 0.35f);
            return b;
        }
        case Id::Cough: {
            Buf b(0.6f);
            for (int k = 0; k < 2; k++) noiseBurst(b, k * 0.26f, 0.25f, 1, 0.01f, 0.07f);
            highpass(b, 250);
            lowpass(b, 1800);
            tone(b, 0, 0.2f, 180, 140, 0.3f, 0.06f);
            normalize(b, 0.6f);
            return b;
        }
        case Id::Geiger: {
            Buf b(0.02f);
            noiseBurst(b, 0, 0.02f, 1, 0.0005f, 0.002f);
            highpass(b, 1500);
            normalize(b, 0.5f);
            return b;
        }
        case Id::LevelUp: {
            Buf b(0.8f);
            const float notes[4] = {523, 659, 784, 1046};
            for (int k = 0; k < 4; k++) tone(b, k * 0.11f, k == 3 ? 0.45f : 0.14f, notes[k], notes[k], 0.45f, k == 3 ? 0.25f : 0.08f, true);
            lowpass(b, 4000);
            normalize(b, 0.45f);
            return b;
        }
        case Id::Click: {
            Buf b(0.05f);
            tone(b, 0, 0.04f, 1800, 1200, 0.6f, 0.01f);
            normalize(b, 0.35f);
            return b;
        }
        case Id::Drip: {
            Buf b(0.5f);
            tone(b, 0, 0.5f, 1300, 2400, 0.6f, 0.06f);
            lowpass(b, 3000);
            normalize(b, 0.25f);
            return b;
        }
        case Id::Achievement: {
            Buf b(1.0f);
            tone(b, 0, 0.16f, 784, 784, 0.4f, 0.1f, true);
            tone(b, 0.15f, 0.16f, 988, 988, 0.4f, 0.1f, true);
            tone(b, 0.3f, 0.6f, 1175, 1175, 0.45f, 0.3f, true);
            tone(b, 0.3f, 0.6f, 1568, 1568, 0.2f, 0.3f);
            lowpass(b, 4500);
            normalize(b, 0.45f);
            return b;
        }
        case Id::Heartbeat: {
            Buf b(0.5f);
            tone(b, 0, 0.12f, 70, 45, 1, 0.05f);
            tone(b, 0.18f, 0.12f, 65, 40, 0.8f, 0.05f);
            normalize(b, 0.7f);
            return b;
        }
        case Id::Door: {
            Buf b(0.7f);
            noiseBurst(b, 0, 0.7f, 1, 0.005f, 0.2f);
            lowpass(b, 500);
            tone(b, 0, 0.6f, 90, 50, 0.8f, 0.2f);
            normalize(b, 0.7f);
            return b;
        }
        case Id::Breath: {
            Buf b(1.4f);
            for (size_t i = 0; i < b.n(); i++) {
                float t = b.t(i);
                float e = t < 0.6f ? std::sin(t / 0.6f * 3.14159f) : (t > 0.75f ? std::sin((t - 0.75f) / 0.6f * 3.14159f) * 0.7f : 0);
                b.s[i] = noise() * std::max(0.0f, e);
            }
            highpass(b, 300);
            lowpass(b, 1600);
            normalize(b, 0.3f);
            return b;
        }
        default: return Buf(0.01f);
    }
}
}  // namespace

void init() {
    if (g_ready || !IsAudioDeviceReady()) return;
    for (int i = 0; i < (int)Id::Count; i++) {
        Buf b = make((Id)i);
        std::vector<short> pcm(b.n());
        for (size_t k = 0; k < b.n(); k++) pcm[k] = (short)std::clamp(b.s[k] * 32767.0f, -32767.0f, 32767.0f);
        Wave w{};
        w.frameCount = (unsigned)pcm.size();
        w.sampleRate = kRate;
        w.sampleSize = 16;
        w.channels = 1;
        w.data = pcm.data();
        Slot& s = g_slots[i];
        s.base = LoadSoundFromWave(w);
        s.ok = IsSoundValid(s.base);
        if (s.ok)
            for (auto& a : s.alias) a = LoadSoundAlias(s.base);
    }
    g_ready = true;
    LOGI("sfx: %d effects synthesized", (int)Id::Count);
}

void shutdown() {
    if (!g_ready) return;
    for (auto& s : g_slots) {
        if (!s.ok) continue;
        for (auto& a : s.alias) UnloadSoundAlias(a);
        UnloadSound(s.base);
        s.ok = false;
    }
    g_ready = false;
}

void play(Id id, float volume, float pitch) {
    int i = (int)id;
    if (i < 0 || i >= (int)Id::Count) return;
    g_counts[i]++;
    if (!g_ready || !g_slots[i].ok) return;
    Slot& s = g_slots[i];
    Sound& snd = s.alias[s.next];
    s.next = (s.next + 1) % kAliases;
    SetSoundVolume(snd, std::clamp(volume, 0.0f, 1.0f));
    SetSoundPitch(snd, std::clamp(pitch, 0.25f, 4.0f));
    PlaySound(snd);
}

int playCount(Id id) {
    int i = (int)id;
    return (i < 0 || i >= (int)Id::Count) ? 0 : g_counts[i];
}

}  // namespace core::sfx
