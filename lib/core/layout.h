#pragma once

#include "canvas.h"
#include "match.h"

namespace sb {

constexpr Color kDigitColor = rgb(255, 255, 255);
constexpr Color kFoulColor = rgb(255, 180, 0);
constexpr Color kNoEntryColor = rgb(255, 0, 0);
constexpr Color kNoEntryBarColor = rgb(255, 255, 255);
// Distinct from the digits the gauge sits between.
constexpr Color kGaugeColor = rgb(0, 160, 255);

enum class ScorePart : uint8_t { None, Points, Fouls };

struct Rect {
  int x, y, width, height;
};
// The area a team's score is centred in, and the square around one of its foul circles.
Rect scoreZone(Team team);
Rect foulCircle(Team team, int index);

// Each team owns one half of the canvas: foul circles on the outer edge, score centred in the rest.
// refused: the part of refusedTeam's half replaced by no-entry signs.
void drawScore(Canvas& canvas, const Score& score, ScorePart refused = ScorePart::None, Team refusedTeam = Team::Left);

// Vertical gauge in the gap between the two scores, drawn over drawScore().
void drawBrightnessGauge(Canvas& canvas, uint8_t level);

// Whole-canvas confirmation shown while the reset button is held: the bar fills as heldMs nears totalMs.
void drawResetPrompt(Canvas& canvas, uint32_t heldMs, uint32_t totalMs);

}  // namespace sb
