#include "layout.h"

#include <initializer_list>

#include "brightness.h"
#include "digit_font.h"
#include "text.h"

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
constexpr int kNoEntryDiameter = 40;  // Of the sign that stands in for a score.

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

constexpr int kPromptScale = 2;
constexpr int kPromptLineGap = 4;
constexpr int kPromptTop = 4;
constexpr int kBarWidth = 100;
constexpr int kBarHeight = 10;
constexpr int kBarTop = kCanvasHeight - kPromptTop - kBarHeight;

// Draws a rectangle outline, one pixel thick.
void drawFrame(Canvas& canvas, int x, int y, int width, int height, Color color) {
  canvas.fillRect(x, y, width, 1, color);
  canvas.fillRect(x, y + height - 1, width, 1, color);
  canvas.fillRect(x, y, 1, height, color);
  canvas.fillRect(x + width - 1, y, 1, height, color);
}

void drawCentredText(Canvas& canvas, int y, const char* text) {
  drawText(canvas, (kCanvasWidth - textWidth(text, kPromptScale)) / 2, y, text, kPromptScale, kDigitColor);
}

// No-entry sign: a red disc crossed by a white horizontal bar.
void drawNoEntry(Canvas& canvas, int x, int y, int diameter) {
  canvas.drawRing(x, y, diameter, diameter, kNoEntryColor);
  const int barWidth = diameter * 7 / 10;
  const int barHeight = diameter / 6;
  canvas.fillRect(x + (diameter - barWidth) / 2, y + (diameter - barHeight) / 2, barWidth, barHeight, kNoEntryBarColor);
}

}  // namespace

Rect scoreZone(Team team) { return {kZones[static_cast<int>(team)].score, kTop, kScoreZoneWidth, kDigitHeight}; }

Rect foulCircle(Team team, int index) {
  return {kZones[static_cast<int>(team)].fouls, kTop + index * kFoulPitch, kFoulDiameter, kFoulDiameter};
}

void drawScore(Canvas& canvas, const Score& score, ScorePart refused, Team refusedTeam) {
  canvas.fill(0);
  for (Team team : {Team::Left, Team::Right}) {
    const Zones& zones = kZones[static_cast<int>(team)];
    const TeamScore& s = score.of(team);
    const ScorePart teamRefused = team == refusedTeam ? refused : ScorePart::None;
    for (int i = 0; i < kFoulsPerPenalty; i++) {
      if (teamRefused == ScorePart::Fouls) {
        drawNoEntry(canvas, zones.fouls, kTop + i * kFoulPitch, kFoulDiameter);
        continue;
      }
      const int thickness = i < s.fouls ? kFoulDiameter : kFoulOutline;
      canvas.drawRing(zones.fouls, kTop + i * kFoulPitch, kFoulDiameter, thickness, kFoulColor);
    }
    if (teamRefused == ScorePart::Points) {
      drawNoEntry(canvas, zones.score + (kScoreZoneWidth - kNoEntryDiameter) / 2, (kCanvasHeight - kNoEntryDiameter) / 2, kNoEntryDiameter);
      continue;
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

void drawResetPrompt(Canvas& canvas, uint32_t heldMs, uint32_t totalMs) {
  canvas.fill(0);
  // Shown to a French-speaking audience.
  drawCentredText(canvas, kPromptTop, "Nouveau");
  drawCentredText(canvas, kPromptTop + kTextHeight * kPromptScale + kPromptLineGap, "match ?");

  const int x = (kCanvasWidth - kBarWidth) / 2;
  drawFrame(canvas, x, kBarTop, kBarWidth, kBarHeight, kDigitColor);
  const uint32_t held = heldMs < totalMs ? heldMs : totalMs;
  canvas.fillRect(x, kBarTop, static_cast<int>(kBarWidth * held / totalMs), kBarHeight, kDigitColor);
}

}  // namespace sb
