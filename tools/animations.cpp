// Renders every animation of lib/core/animations.cpp to preview/animations/<id>.rgb (raw RGB
// frames) and lists them in preview/animations/manifest.tsv; tools/make_animations.py turns them
// into GIFs and a page. With the argument "right", the right team acts and the scores have two digits.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#include "animations.h"
#include "layout.h"

using namespace sb;

namespace {

constexpr uint32_t kFrameMs = 40;
constexpr uint32_t kHoldMs = 1000;  // The score screen before the animation, then after it.

void render(AnimationKind kind, Action action, Score before, FILE* manifest) {
  static Canvas canvas, screenBefore, screenAfter;
  // Replays the action on the score before, as the firmware does.
  Score next = before;
  const Team team = teamOf(action);
  if (isFoul(action)) next.of(team).fouls++;
  else next.of(team).points++;
  drawScore(screenBefore, before);
  drawScore(screenAfter, next);
  for (size_t i = 0; i < animationCount(kind); i++) {
    const AnimationInfo& info = animationInfo(kind, i);
    startAnimation(kind, i, team, before, next);
    FILE* file = fopen((std::string("preview/animations/") + info.id + ".rgb").c_str(), "wb");
    for (uint32_t t = 0; t < kHoldMs + info.durationMs + kHoldMs; t += kFrameMs) {
      if (t < kHoldMs) canvas = screenBefore;
      else if (t >= kHoldMs + info.durationMs) canvas = screenAfter;
      else drawAnimation(canvas, t - kHoldMs);
      for (Color c : canvas.pixels) {
        const uint8_t pixel[3] = {static_cast<uint8_t>(((c >> 11) & 0x1F) * 255 / 31), static_cast<uint8_t>(((c >> 5) & 0x3F) * 255 / 63),
                                  static_cast<uint8_t>((c & 0x1F) * 255 / 31)};
        fwrite(pixel, 1, 3, file);
      }
    }
    fclose(file);
    fprintf(manifest, "%s\t%s\t%s\t%u\n", info.id, kind == AnimationKind::Point ? "point" : "foul", info.name, static_cast<unsigned>(info.durationMs));
  }
}

}  // namespace

int main(int argc, char** argv) {
  const bool right = argc > 1 && !strcmp(argv[1], "right");
  std::filesystem::create_directories("preview/animations");
  FILE* manifest = fopen("preview/animations/manifest.tsv", "w");
  if (right) {
    // The right team scores, 12-9 becomes 12-10; then it takes its second foul.
    render(AnimationKind::Point, Action::PointRight, Score{{{12, 0}, {9, 1}}}, manifest);
    render(AnimationKind::Foul, Action::FoulRight, Score{{{12, 0}, {10, 1}}}, manifest);
  } else {
    // The left team scores, 3-2 becomes 4-2; then it takes its second foul.
    render(AnimationKind::Point, Action::PointLeft, Score{{{3, 1}, {2, 0}}}, manifest);
    render(AnimationKind::Foul, Action::FoulLeft, Score{{{4, 1}, {2, 0}}}, manifest);
  }
  fclose(manifest);
  return 0;
}
