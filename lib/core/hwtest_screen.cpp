#include "hwtest_screen.h"

#include "buttons.h"
#include "text.h"

namespace sb {

namespace {

constexpr int kModules = 4;
constexpr int kModuleWidth = kCanvasWidth / kModules;

constexpr Color kRed = rgb(255, 0, 0);
constexpr Color kGreen = rgb(0, 255, 0);
constexpr Color kBlue = rgb(0, 0, 255);
constexpr Color kWhite = rgb(255, 255, 255);

constexpr int kMark = 6;
constexpr int kNumberScale = 3;
constexpr int kNumberTop = 14;
constexpr int kNameScale = 2;
constexpr int kNameTop = 40;
constexpr int kSquare = 6;
constexpr int kSquarePitch = 16;
constexpr int kSquareTop = kCanvasHeight - kSquare - 2;

void drawFrame(Canvas& canvas, int x, int y, int width, int height, Color color) {
  canvas.fillRect(x, y, width, 1, color);
  canvas.fillRect(x, y + height - 1, width, 1, color);
  canvas.fillRect(x, y, 1, height, color);
  canvas.fillRect(x + width - 1, y, 1, height, color);
}

// Arrow pointing up, 7 wide and 10 high.
void drawArrow(Canvas& canvas, int x, int y, Color color) {
  for (int row = 0; row < 4; row++) canvas.fillRect(x + 3 - row, y + row, 2 * row + 1, 1, color);
  canvas.fillRect(x + 2, y + 4, 3, 6, color);
}

}  // namespace

void drawHardwareTest(Canvas& canvas, const char* buttonName, uint8_t heldMask, bool expanderDetected) {
  canvas.fill(0);
  for (int m = 0; m < kModules; m++) {
    const int x = m * kModuleWidth;
    drawFrame(canvas, x, 0, kModuleWidth, kCanvasHeight, kBlue);
    canvas.fillRect(x + 2, 2, kMark, kMark, kRed);
    drawArrow(canvas, x + kModuleWidth - 10, 2, kGreen);
    const char number[2] = {static_cast<char>('1' + m), 0};
    drawText(canvas, x + (kModuleWidth - textWidth(number, kNumberScale)) / 2, kNumberTop, number, kNumberScale, kWhite);
  }
  if (buttonName) {
    // Cleared first: the name runs across the module frames.
    const int width = textWidth(buttonName, kNameScale);
    canvas.fillRect((kCanvasWidth - width) / 2 - 2, kNameTop - 2, width + 4, kTextHeight * kNameScale + 4, 0);
    drawText(canvas, (kCanvasWidth - textWidth(buttonName, kNameScale)) / 2, kNameTop, buttonName, kNameScale, kWhite);
  }
  if (!expanderDetected) return;
  const int left = (kCanvasWidth - (static_cast<int>(kButtonCount) - 1) * kSquarePitch - kSquare) / 2;
  for (int pin = 0; pin < static_cast<int>(kButtonCount); pin++) {
    const int x = left + pin * kSquarePitch;
    canvas.fillRect(x - 1, kSquareTop - 1, kSquare + 2, kSquare + 2, 0);
    if (heldMask & (1u << pin)) {
      canvas.fillRect(x, kSquareTop, kSquare, kSquare, kWhite);
    } else {
      drawFrame(canvas, x, kSquareTop, kSquare, kSquare, kWhite);
    }
  }
}

}  // namespace sb
