#pragma once

#include <cstdint>

namespace sb {

constexpr int kCanvasWidth = 128;
constexpr int kCanvasHeight = 64;

using Color = uint16_t;  // RGB565, the panel library's native format.

constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<Color>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// The whole display as seen by the audience, origin top-left. Drawing outside is clipped.
struct Canvas {
  Color pixels[kCanvasWidth * kCanvasHeight];

  void fill(Color color) { fillRect(0, 0, kCanvasWidth, kCanvasHeight, color); }
  void set(int x, int y, Color color) {
    if (x >= 0 && x < kCanvasWidth && y >= 0 && y < kCanvasHeight) pixels[y * kCanvasWidth + x] = color;
  }
  void fillRect(int x, int y, int width, int height, Color color);
  // 1-bit glyph: one row per entry, leftmost pixel in bit `width - 1`.
  void drawGlyph(int x, int y, const uint32_t* rows, int width, int height, Color color);
  // Ring inscribed in the square at (x, y); thickness >= diameter / 2 gives a disc.
  void drawRing(int x, int y, int diameter, int thickness, Color color);
};

}  // namespace sb
