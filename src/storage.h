#pragma once

#include "match.h"

// The match's action list and the brightness level in flash (NVS). A save is atomic: after a
// power cut the stored value is either the previous or the new one.
namespace storage {

void begin();
void load(sb::Match& match);
void save(const sb::Match& match);
// Index in sb::kBrightnessPercents.
uint8_t loadBrightnessLevel();
void saveBrightnessLevel(uint8_t level);

}  // namespace storage
