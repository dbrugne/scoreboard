#pragma once

#include <cstdint>

namespace sb {

// The brightness button cycles through these levels; the first is the factory default.
constexpr uint8_t kBrightnessPercents[] = {25, 50, 75};
constexpr uint8_t kBrightnessLevels = sizeof(kBrightnessPercents);

constexpr uint8_t nextBrightnessLevel(uint8_t level) { return (level + 1) % kBrightnessLevels; }

}  // namespace sb
