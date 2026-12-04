#pragma once

#include "canvas.h"
#include "match.h"

namespace sb {

constexpr Color kDigitColor = rgb(255, 255, 255);
constexpr Color kFoulColor = rgb(255, 180, 0);
// Distinct from the digits the gauge sits between.
constexpr Color kGaugeColor = rgb(0, 160, 255);

// Each team owns one half of the canvas: foul circles on the outer edge, score centred in the rest.
void drawScore(Canvas& canvas, const Score& score);

// Vertical gauge in the gap between the two scores, drawn over drawScore().
void drawBrightnessGauge(Canvas& canvas, uint8_t level);

}  // namespace sb
