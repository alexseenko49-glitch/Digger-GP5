// core/sfx.h — short sound effects synthesized at start-up (no audio files needed).
//
// Every effect is generated procedurally into a raylib Wave (noise bursts, chirps, plucks,
// clicks) and kept as a Sound with a few aliases so that overlapping plays work. When there is
// no audio device (headless runs, CI) play() only counts the request, so gameplay code can
// call it unconditionally and tests can check that a hook fired.
#pragma once

namespace core::sfx {

enum class Id {
    Step = 0,      // footstep on asphalt / floor
    StepWet,       // splash in water
    Pickup,        // item taken
    Coin,          // money
    Hit,           // melee hit
    Hurt,          // player takes damage
    Squeak,        // rat
    Cough,         // gas without protection
    Geiger,        // dosimeter click
    LevelUp,       // arpeggio
    Click,         // UI / switch
    Drip,          // ambience in shelters
    Achievement,   // fanfare
    Heartbeat,     // low health
    Door,          // heavy door / hatch
    Breath,        // breathing through a gas mask
    Count
};

void init();       // after core::audio::init() (needs the audio device); safe to call without one
void shutdown();
// volume 0..1, pitch multiplier (1 = original)
void play(Id id, float volume = 1.0f, float pitch = 1.0f);
// number of play() requests per id since start (works without an audio device)
int playCount(Id id);

}  // namespace core::sfx
