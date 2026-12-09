// Renders sample screens to preview/*.bmp on the host: `pio run -e preview -t exec`.
#include <cstdio>
#include <filesystem>
#include <string>

#include "brightness.h"
#include "hwtest_screen.h"
#include "layout.h"
#include "splash.h"

using namespace sb;

namespace {

constexpr int kScale = 8;  // Screen pixels per LED, the last one left dark to show the LED grid.

void put32(FILE* f, uint32_t v) { fwrite(&v, 4, 1, f); }
void put16(FILE* f, uint16_t v) { fwrite(&v, 2, 1, f); }

void writeBmp(const Canvas& canvas, const std::string& path) {
  const int width = kCanvasWidth * kScale;
  const int height = kCanvasHeight * kScale;
  FILE* f = fopen(path.c_str(), "wb");
  fputs("BM", f);
  put32(f, 54 + width * height * 3);
  put32(f, 0);
  put32(f, 54);
  put32(f, 40);
  put32(f, width);
  put32(f, -height);  // Negative height: rows stored top to bottom.
  put16(f, 1);
  put16(f, 24);
  for (int i = 0; i < 6; i++) put32(f, 0);
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const bool lit = x % kScale != kScale - 1 && y % kScale != kScale - 1;
      const Color c = lit ? canvas.pixels[(y / kScale) * kCanvasWidth + x / kScale] : 0;
      const uint8_t bgr[3] = {uint8_t((c & 0x1F) << 3), uint8_t((c >> 5 & 0x3F) << 2), uint8_t((c >> 11) << 3)};
      fwrite(bgr, 3, 1, f);
    }
  }
  fclose(f);
}

}  // namespace

int main() {
  // {left points, left fouls, right points, right fouls}
  const int samples[][4] = {{0, 0, 0, 0}, {7, 1, 12, 2}, {19, 2, 18, 0}, {10, 2, 11, 1}, {3, 0, 4, 2}, {5, 1, 6, 0}, {8, 2, 9, 1}};
  std::filesystem::create_directories("preview");
  static Canvas canvas;
  for (const auto& s : samples) {
    Score score;
    score.of(Team::Left) = {uint8_t(s[0]), uint8_t(s[1])};
    score.of(Team::Right) = {uint8_t(s[2]), uint8_t(s[3])};
    drawScore(canvas, score);
    char name[64];
    snprintf(name, sizeof(name), "preview/score_%02d_%02d.bmp", s[0], s[2]);
    writeBmp(canvas, name);
    printf("%s\n", name);
  }
  for (uint8_t level = 0; level < kBrightnessLevels; level++) {
    drawScore(canvas, Score{{{19, 2}, {18, 0}}});
    drawBrightnessGauge(canvas, level);
    char name[64];
    snprintf(name, sizeof(name), "preview/brightness_%d.bmp", kBrightnessPercents[level]);
    writeBmp(canvas, name);
    printf("%s\n", name);
  }
  drawScore(canvas, Score{{{7, 1}, {12, 2}}}, ScorePart::Points, Team::Left);
  writeBmp(canvas, "preview/ignored_point_left.bmp");
  drawScore(canvas, Score{{{7, 1}, {12, 2}}}, ScorePart::Fouls, Team::Right);
  writeBmp(canvas, "preview/ignored_foul_right.bmp");
  for (uint32_t ms : {100u, 300u, 600u, 1000u, 2000u}) {
    drawSplash(canvas, ms);
    char name[64];
    snprintf(name, sizeof(name), "preview/splash_%04u.bmp", ms);
    writeBmp(canvas, name);
  }
  drawHardwareTest(canvas, "POINT L", 0b0000010, true);
  writeBmp(canvas, "preview/hwtest.bmp");
  printf("preview/hwtest.bmp\n");
  drawResetPrompt(canvas, 3, 5);
  writeBmp(canvas, "preview/reset_prompt.bmp");
  printf("preview/reset_prompt.bmp\n");
}
