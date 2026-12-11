// Hardware test firmware: checks the four modules, the expander, every button and the speaker, without
// touching the stored match. Build and flash with `pio run -e hwtest -t upload`.
#include <Arduino.h>

#include "audio.h"
#include "buttons.h"
#include "display.h"
#include "expander.h"
#include "hwtest_screen.h"
#include "version.h"

namespace {

constexpr uint32_t kPollMs = 10;
constexpr uint32_t kDetectMs = 2000;
constexpr uint8_t kBrightnessPercent = 25;
constexpr uint16_t kToneHz = 880;
constexpr uint16_t kToneMs = 300;

sb::Canvas canvas;
const char* latestName = nullptr;
uint8_t held = 0;

void render() {
  sb::drawHardwareTest(canvas, latestName, held, expander::detected());
  display::show(canvas);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("Firmware version %s (hardware test)\n", sb::kFirmwareVersion);
  if (!display::begin(kBrightnessPercent)) {
    Serial.println("Display driver failed to start");
    return;
  }
  render();
  Serial.printf("Test pattern shown %lu ms after boot, refresh %d Hz\n", millis(), display::refreshRateHz());
  expander::begin();
  expander::detect();
  render();
  if (audio::begin()) {
    audio::tone(kToneHz, kToneMs);
    Serial.println("Tone played");
  }
}

void loop() {
  static uint32_t lastDetect = 0;
  // Sleeps between two polls, leaving the processor to the other tasks.
  delay(kPollMs);
  const uint32_t now = millis();

  bool changed = false;
  if (!expander::detected() && now - lastDetect >= kDetectMs) {
    lastDetect = now;
    changed = expander::detect();
  }

  // Raw levels, without debounce: a bouncing contact shows as several presses on the console.
  uint8_t pressed = 0;
  const bool wasDetected = expander::detected();
  if (!expander::read(pressed) && wasDetected) changed = true;
  for (size_t pin = 0; pin < sb::kButtonCount; pin++) {
    const uint8_t bit = 1u << pin;
    if ((pressed & bit) && !(held & bit)) {
      latestName = sb::buttonName(static_cast<sb::Button>(pin));
      Serial.printf("%s pressed (P%u)\n", latestName, static_cast<unsigned>(pin));
    }
  }
  if (pressed != held) changed = true;
  held = pressed;

  if (changed) render();
}
