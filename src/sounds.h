#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// The recordings of sounds/, converted by tools/make_sounds.py.
namespace sounds {

constexpr uint32_t kSampleRate = 24000;  // Hz, mono, 16-bit.

struct Sound {
  const char* name;  // Event, as named in tools/make_sounds.py.
  const int16_t* samples;
  size_t count;
};

// Returns null when no recording is built in for that event.
const Sound* find(const char* name);

}  // namespace sounds
