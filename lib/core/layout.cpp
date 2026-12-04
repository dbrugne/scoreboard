#include "layout.h"

#include <initializer_list>

#include "brightness.h"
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

constexpr int kGaugeWidth = 6;
constexpr int kGaugeGap = 2;
constexpr int kGaugeSegment = (kDigitHeight - (kBrightnessLevels - 1) * kGaugeGap) / kBrightnessLevels;

// Draws a rectangle outline, one pixel thick.
void drawFrame(Canvas& canvas, int x, int y, int width, int height, Color color) {
  canvas.fillRect(x, y, width, 1, color);
  canvas.fillRect(x, y + height - 1, width, 1, color);
  canvas.fillRect(x, y, 1, height, color);
  canvas.fillRect(x + width - 1, y, 1, height, color);
}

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

void drawBrightnessGauge(Canvas& canvas, uint8_t level) {
  const int x = (kCanvasWidth - kGaugeWidth) / 2;
  for (int i = 0; i < kBrightnessLevels; i++) {
    // Segment 0 is the lowest.
    const int y = kTop + (kBrightnessLevels - 1 - i) * (kGaugeSegment + kGaugeGap);
    if (i <= level) {
      canvas.fillRect(x, y, kGaugeWidth, kGaugeSegment, kGaugeColor);
    } else {
      drawFrame(canvas, x, y, kGaugeWidth, kGaugeSegment, kGaugeColor);
    }
  }
}

}  // namespace sb
