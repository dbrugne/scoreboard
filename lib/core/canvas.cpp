#include "canvas.h"

namespace sb {

void Canvas::fillRect(int x, int y, int width, int height, Color color) {
  for (int j = y; j < y + height; j++) {
    for (int i = x; i < x + width; i++) set(i, j, color);
  }
}

void Canvas::drawGlyph(int x, int y, const uint32_t* rows, int width, int height, Color color) {
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      if (rows[j] >> (width - 1 - i) & 1) set(x + i, y + j, color);
    }
  }
}

void Canvas::drawRing(int x, int y, int diameter, int thickness, Color color) {
  // Distances are measured from pixel centers in half-pixel units, which keeps even diameters symmetric.
  const int outer = diameter * diameter;
  const int hole = diameter - 2 * thickness;
  for (int j = 0; j < diameter; j++) {
    for (int i = 0; i < diameter; i++) {
      const int dx = 2 * i + 1 - diameter;
      const int dy = 2 * j + 1 - diameter;
      const int d = dx * dx + dy * dy;
      if (d <= outer && (hole <= 0 || d > hole * hole)) set(x + i, y + j, color);
    }
  }
}

}  // namespace sb
