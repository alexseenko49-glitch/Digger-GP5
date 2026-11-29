// core/audio.h — music playback (the original only has music: menu theme, running theme, bunnies).
#pragma once

namespace core::audio {

enum class Track { Menu = 0, Run = 1, Bunny = 2, Count };

void init();          // InitAudioDevice + loads tracks from assets/music (from memory: works from APK)
void shutdown();
void update(float dt);   // streams + fades; call once per frame

// Context drives which track plays: in the main menu the menu theme loops (if enabled);
// in game the run theme fades in while the player runs (if enabled); bunny plays on request.
void setInMenu(bool menu);
void setRunning(bool running);
void setBunny(bool on);

bool enabled(Track t);          // user setting ("menu", "run" switches)
void setEnabled(Track t, bool on);
void setMasterVolume(float v);

}  // namespace core::audio
