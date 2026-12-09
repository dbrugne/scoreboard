#include "splash.h"

namespace sb {

namespace {

constexpr Color kSparkleColors[2] = {rgb(255, 220, 0), rgb(255, 255, 255)};
constexpr int kSparkles = 24;           // Shown at once, anywhere on the dark pixels.
constexpr uint32_t kSparkleLifeMs = 240;
constexpr uint32_t kSparkleLitMs = 160;  // Of its life; dark for the rest, so the sparkles twinkle.
constexpr int kSparkleTries = 8;
constexpr int kMinScale = 8;             // Out of 256: the size the zoom starts from.

bool lit(int x, int y) {
  return x >= 0 && x < kCanvasWidth && y >= 0 && y < kCanvasHeight && kSplashImage[y * kCanvasWidth + x] != 0;
}

// Scrambles a number: the sparkles look random yet depend only on the elapsed time.
uint32_t hash(uint32_t v) {
  v ^= v >> 16;
  v *= 0x7FEB352Du;
  v ^= v >> 15;
  v *= 0x846CA68Bu;
  v ^= v >> 16;
  return v;
}

// The image scaled by scale / 256 around the centre of the canvas, nearest pixel.
void drawZoomed(Canvas& canvas, int scale) {
  for (int y = 0; y < kCanvasHeight; y++) {
    // Distances from the centre in half pixels, so the centre falls between the two middle pixels.
    const int sy = (2 * y + 1 - kCanvasHeight) * 256 / scale;
    for (int x = 0; x < kCanvasWidth; x++) {
      const int sx = (2 * x + 1 - kCanvasWidth) * 256 / scale;
      const bool inside = sx >= -kCanvasWidth && sx < kCanvasWidth && sy >= -kCanvasHeight && sy < kCanvasHeight;
      canvas.pixels[y * kCanvasWidth + x] =
          inside ? kSplashImage[(sy + kCanvasHeight) / 2 * kCanvasWidth + (sx + kCanvasWidth) / 2] : 0;
    }
  }
}

void drawSparkles(Canvas& canvas, uint32_t sinceZoomMs) {
  for (uint32_t i = 0; i < kSparkles; i++) {
    // Staggered lives: the sparkles do not all appear and vanish together.
    const uint32_t age = sinceZoomMs + i * kSparkleLifeMs / kSparkles;
    if (age % kSparkleLifeMs >= kSparkleLitMs) continue;
    const uint32_t life = age / kSparkleLifeMs;
    for (uint32_t attempt = 0; attempt < kSparkleTries; attempt++) {
      const uint32_t h = hash(i * 7919u + life * 104729u + attempt);
      const int x = h % kCanvasWidth;
      const int y = (h >> 8) % kCanvasHeight;
      if (lit(x, y)) continue;
      canvas.set(x, y, kSparkleColors[(h >> 16) & 1]);
      break;
    }
  }
}

}  // namespace

void drawSplash(Canvas& canvas, uint32_t elapsedMs) {
  if (elapsedMs < kSplashZoomMs) {
    // Fast at first, slowing as it nears full size.
    const int left = 1024 - static_cast<int>(elapsedMs * 1024 / kSplashZoomMs);
    const int scale = 256 - ((256 * left * left) >> 20);
    drawZoomed(canvas, scale < kMinScale ? kMinScale : scale);
    return;
  }
  for (int i = 0; i < kCanvasWidth * kCanvasHeight; i++) canvas.pixels[i] = kSplashImage[i];
  drawSparkles(canvas, elapsedMs - kSplashZoomMs);
}

}  // namespace sb
