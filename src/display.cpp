#include "display.h"

#include "ESP32-HUB75-MatrixPanel-I2S-DMA.h"
#include "ESP32-HUB75-VirtualMatrixPanel_T.hpp"

namespace display {

namespace {

constexpr int kModules = 4;
// A module in its native landscape orientation.
constexpr int kModuleWidth = 64;
constexpr int kModuleHeight = 32;

// R1 G1 B1, R2 G2 B2, A B C D E, LAT OE CLK, as wired on the Waveshare board.
const HUB75_I2S_CFG::i2s_pins kPins = {4, 5, 6, 7, 15, 16, 18, 8, 3, 42, 9, 40, 2, 41};

// How a module is turned to stand in portrait.
enum class Rotation { Clockwise, CounterClockwise };
// Per module, left to right as seen by the audience.
constexpr Rotation kRotations[kModules] = {
    Rotation::Clockwise, Rotation::CounterClockwise, Rotation::Clockwise, Rotation::CounterClockwise};

// 1/8-scan modules: the library maps them from a panel twice as wide and half as high.
using Panel = VirtualMatrixPanel_T<CHAIN_NONE, ScanTypeMapping<FOUR_SCAN_32PX_HIGH>>;

MatrixPanel_I2S_DMA* dma = nullptr;
Panel* panel = nullptr;
sb::Canvas shown;
bool shownValid = false;

// The single place where a canvas pixel becomes a library coordinate.
void drawPixel(int x, int y, sb::Color color) {
  const int module = x / kModuleHeight;
  const int px = x % kModuleHeight;
  const bool clockwise = kRotations[module] == Rotation::Clockwise;
  const int nativeX = clockwise ? y : kModuleWidth - 1 - y;
  const int nativeY = clockwise ? kModuleHeight - 1 - px : px;
  // The library numbers the chain from its far end.
  panel->drawPixel((kModules - 1 - module) * kModuleWidth + nativeX, nativeY, color);
}

}  // namespace

bool begin(uint8_t brightnessPercent) {
  HUB75_I2S_CFG config(kModuleWidth * 2, kModuleHeight / 2, kModules, kPins);
  config.driver = HUB75_I2S_CFG::ICN2038S;
  // The library's constructor leaves line_decoder uninitialised. Whatever the stack held decides
  // the row addressing: with the value 1, every row address is 0 and the modules light one row
  // in eight, all rows superimposed on it.
  config.line_decoder = HUB75_I2S_CFG::TYPE138;
  config.clkphase = false;
  // 5 bits per colour at 8 MHz gives 162 Hz on four modules; more bits or modules lower it.
  config.i2sspeed = HUB75_I2S_CFG::HZ_8M;
  config.min_refresh_rate = 120;
  config.setPixelColorDepthBits(5);

  dma = new MatrixPanel_I2S_DMA(config);
  if (!dma->begin()) return false;
  setBrightness(brightnessPercent);
  panel = new Panel(1, kModules, kModuleWidth, kModuleHeight);
  panel->setDisplay(*dma);
  return true;
}

void setBrightness(uint8_t percent) { dma->setBrightness8(percent * 255 / 100); }

void show(const sb::Canvas& canvas) {
  for (int y = 0; y < sb::kCanvasHeight; y++) {
    for (int x = 0; x < sb::kCanvasWidth; x++) {
      const int i = y * sb::kCanvasWidth + x;
      if (shownValid && shown.pixels[i] == canvas.pixels[i]) continue;
      shown.pixels[i] = canvas.pixels[i];
      drawPixel(x, y, canvas.pixels[i]);
    }
  }
  shownValid = true;
}

int refreshRateHz() { return dma->calculated_refresh_rate; }

}  // namespace display
