#pragma once

#include "canvas.h"

namespace sb {

constexpr uint32_t kSplashZoomMs = 1000;  // The image grows from the centre for this long.
constexpr uint32_t kSplashMs = 3000;      // Whole splash: the zoom, then the full image with sparkles.

// The image of assets/splash.png, converted by tools/make_splash.py.
extern const Color kSplashImage[kCanvasWidth * kCanvasHeight];

// The splash as it stands elapsedMs after its start. The same elapsedMs always gives the same picture.
void drawSplash(Canvas& canvas, uint32_t elapsedMs);

}  // namespace sb
