#pragma once

#include <cstdint>

#include "sounds.h"

// The on-board audio codec, amplifier and speaker (docs/HARDWARE.md).
namespace audio {

// Configures the codec and the audio link. Returns false, and prints why, when the codec does not answer.
bool begin();
// Both start a sound and return at once. A sound asked while a tone plays follows it; asked while
// a recording plays, it cuts the recording short.
void tone(uint16_t frequencyHz, uint16_t durationMs);
void play(const sounds::Sound& sound);
// Cuts the sound that plays.
void stop();

}  // namespace audio
