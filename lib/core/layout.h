#pragma once

#include "canvas.h"
#include "match.h"

namespace sb {

constexpr Color kDigitColor = rgb(255, 255, 255);
constexpr Color kFoulColor = rgb(255, 180, 0);

// Each team owns one half of the canvas: foul circles on the outer edge, score centred in the rest.
void drawScore(Canvas& canvas, const Score& score);

}  // namespace sb
