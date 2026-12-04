#pragma once

#include "canvas.h"

// The four chained LED modules, addressed as one canvas.
namespace display {

// Returns false when the panel driver cannot start (out of memory).
bool begin(uint8_t brightnessPercent);
void setBrightness(uint8_t percent);
// Sends the pixels that differ from the last shown canvas.
void show(const sb::Canvas& canvas);
int refreshRateHz();

}  // namespace display
