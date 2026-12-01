#include <Arduino.h>

#include "buttons.h"
#include "display.h"
#include "layout.h"
#include "storage.h"

namespace {

constexpr uint8_t kBootButtonPin = 0;  // Active low.
constexpr uint32_t kPollMs = 10;

sb::Match match;
sb::Buttons buttons;
sb::Canvas canvas;

void render() {
  sb::drawScore(canvas, match.score());
  display::show(canvas);
}

void run(sb::Command command) {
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
  }
  if (!changed) return;
  storage::save(match);
  render();
}

// Serial console: one key per command.
void pollSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'q': run(sb::Command::PointLeft); break;
      case 'a': run(sb::Command::FoulLeft); break;
      case 'p': run(sb::Command::PointRight); break;
      case 'l': run(sb::Command::FoulRight); break;
      case 'u': run(sb::Command::Undo); break;
      case 'R': run(sb::Command::Reset); break;
      case '?':
        Serial.printf("refresh %d Hz, %u actions\n", display::refreshRateHz(), (unsigned)match.size());
        Serial.println("q/a: point/foul left, p/l: point/foul right, u: undo, R: reset");
        break;
    }
  }
}

// Without the front buttons, BOOT stands in for the left point button.
void pollButtons(uint32_t now) {
  const uint8_t pressed = digitalRead(kBootButtonPin) == LOW ? 1 << static_cast<int>(sb::Button::PointLeft) : 0;
  sb::InputEvent events[sb::kButtonCount];
  const size_t count = buttons.poll(pressed, now, events);
  for (size_t i = 0; i < count; i++) {
    if (!events[i].ignored) run(events[i].command);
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
  if (!display::begin()) {
    Serial.println("Display driver failed to start");
    return;
  }
  render();
  Serial.printf("Score shown %lu ms after boot\n", millis());
}

void loop() {
  static uint32_t lastPoll = 0;
  const uint32_t now = millis();
  if (now - lastPoll < kPollMs) return;
  lastPoll = now;
  pollButtons(now);
  pollSerial();
}
