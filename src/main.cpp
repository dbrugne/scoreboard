#include <Arduino.h>

#include "brightness.h"
#include "buttons.h"
#include "display.h"
#include "layout.h"
#include "storage.h"

namespace {

constexpr uint8_t kBootButtonPin = 0;  // Active low.
constexpr uint32_t kPollMs = 10;
constexpr uint32_t kGaugeMs = 1000;  // How long the brightness gauge stays after a press.

sb::Match match;
sb::Buttons buttons;
sb::Canvas canvas;

uint8_t brightnessLevel = 0;
bool gaugeOn = false;
uint32_t gaugeSince = 0;

enum class Screen { Score, Gauge, ResetPrompt };
Screen shownScreen = Screen::Score;

Screen currentScreen() {
  if (buttons.resetPending()) return Screen::ResetPrompt;
  return gaugeOn ? Screen::Gauge : Screen::Score;
}

void render(uint32_t now) {
  shownScreen = currentScreen();
  if (shownScreen == Screen::ResetPrompt) {
    sb::drawResetPrompt(canvas, buttons.resetHeldMs(now), sb::kResetHoldMs);
  } else {
    sb::drawScore(canvas, match.score());
    if (shownScreen == Screen::Gauge) sb::drawBrightnessGauge(canvas, brightnessLevel);
  }
  display::show(canvas);
}

void run(sb::Command command, uint32_t now) {
  bool changed = false;
  switch (command) {
    case sb::Command::PointLeft: changed = match.apply(sb::Action::PointLeft); break;
    case sb::Command::PointRight: changed = match.apply(sb::Action::PointRight); break;
    case sb::Command::FoulLeft: changed = match.apply(sb::Action::FoulLeft); break;
    case sb::Command::FoulRight: changed = match.apply(sb::Action::FoulRight); break;
    case sb::Command::Undo: changed = match.undo(); break;
    case sb::Command::Reset:
      changed = match.size() > 0;
      match.reset();
      break;
    case sb::Command::Brightness:
      brightnessLevel = sb::nextBrightnessLevel(brightnessLevel);
      storage::saveBrightnessLevel(brightnessLevel);
      display::setBrightness(sb::kBrightnessPercents[brightnessLevel]);
      gaugeOn = true;
      gaugeSince = now;
      break;
  }
  if (changed) storage::save(match);
  render(now);
}

// Serial console: one key per command.
void pollSerial(uint32_t now) {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'q': run(sb::Command::PointLeft, now); break;
      case 'a': run(sb::Command::FoulLeft, now); break;
      case 'p': run(sb::Command::PointRight, now); break;
      case 'l': run(sb::Command::FoulRight, now); break;
      case 'u': run(sb::Command::Undo, now); break;
      case 'b': run(sb::Command::Brightness, now); break;
      case 'R': run(sb::Command::Reset, now); break;
      case '?':
        Serial.printf("refresh %d Hz, %u actions, brightness %u %%\n", display::refreshRateHz(),
                      (unsigned)match.size(), sb::kBrightnessPercents[brightnessLevel]);
        Serial.println("q/a: point/foul left, p/l: point/foul right, u: undo, b: brightness, R: reset");
        break;
    }
  }
}

// Without the PCF8574, BOOT stands in for the left point button.
void pollButtons(uint32_t now) {
  const uint8_t pressed = digitalRead(kBootButtonPin) == LOW ? 1 << static_cast<int>(sb::Button::PointLeft) : 0;
  sb::InputEvent events[sb::kButtonCount];
  const size_t count = buttons.poll(pressed, now, events);
  for (size_t i = 0; i < count; i++) {
    if (!events[i].ignored) run(events[i].command, now);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(kBootButtonPin, INPUT_PULLUP);
  // Resets the board if loop() stalls.
  enableLoopWDT();

  storage::begin();
  storage::load(match);
  brightnessLevel = storage::loadBrightnessLevel();
  if (!display::begin(sb::kBrightnessPercents[brightnessLevel])) {
    Serial.println("Display driver failed to start");
    return;
  }
  render(millis());
  Serial.printf("Score shown %lu ms after boot\n", millis());
}

void loop() {
  static uint32_t lastPoll = 0;
  const uint32_t now = millis();
  if (now - lastPoll < kPollMs) return;
  lastPoll = now;
  pollButtons(now);
  pollSerial(now);
  if (gaugeOn && now - gaugeSince >= kGaugeMs) gaugeOn = false;
  // The reset prompt's bar moves at every poll; the other screens change only with a command.
  const Screen screen = currentScreen();
  if (screen != shownScreen || screen == Screen::ResetPrompt) render(now);
}
