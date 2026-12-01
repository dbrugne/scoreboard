#include "layout.h"

#include <initializer_list>

#include "digit_font.h"

namespace sb {

namespace {

constexpr int kHalfWidth = kCanvasWidth / 2;
constexpr int kInnerMargin = 6;  // On each side of the centre line.
constexpr int kFoulGap = 3;
constexpr int kDigitGap = 3;
constexpr int kTop = (kCanvasHeight - kDigitHeight) / 2;

constexpr int kFoulDiameter = 14;
constexpr int kFoulPitch = (kDigitHeight - kFoulDiameter) / (kFoulsPerPenalty - 1);
constexpr int kFoulOutline = 2;

constexpr int kScoreZoneWidth = kHalfWidth - kFoulDiameter - kFoulGap - kInnerMargin;

struct Zones {
  int fouls, score;
};
constexpr Zones kZones[2] = {
    {0, kFoulDiameter + kFoulGap},
    {kCanvasWidth - kFoulDiameter, kHalfWidth + kInnerMargin},
};

}  // namespace

void drawScore(Canvas& canvas, const Score& score) {
  canvas.fill(0);
  for (Team team : {Team::Left, Team::Right}) {
    const Zones& zones = kZones[static_cast<int>(team)];
    const TeamScore& s = score.of(team);
    for (int i = 0; i < kFoulsPerPenalty; i++) {
      const int thickness = i < s.fouls ? kFoulDiameter : kFoulOutline;
      canvas.drawRing(zones.fouls, kTop + i * kFoulPitch, kFoulDiameter, thickness, kFoulColor);
    }
    const bool hasTens = s.points >= 10;
    const int width = kDigitWidth + (hasTens ? kNarrowOneWidth + kDigitGap : 0);
    int x = zones.score + (kScoreZoneWidth - width) / 2;
    if (hasTens) {
      canvas.drawGlyph(x, kTop, kNarrowOneRows, kNarrowOneWidth, kDigitHeight, kDigitColor);
      x += kNarrowOneWidth + kDigitGap;
    }
    canvas.drawGlyph(x, kTop, kDigitRows[s.points % 10], kDigitWidth, kDigitHeight, kDigitColor);
  }
}

}  // namespace sb
