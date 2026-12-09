#include <Arduino.h>

#include "animations.h"
#include "audio.h"
#include "brightness.h"
#include "buttons.h"
#include "display.h"
#include "expander.h"
#include "layout.h"
#include "splash.h"
#include "storage.h"

namespace {

constexpr uint32_t kPollMs = 10;
constexpr uint32_t kDetectMs = 2000;  // Between two searches for a missing expander.
constexpr uint16_t kPressToneHz = 880;
constexpr uint16_t kPressToneMs = 300;
constexpr uint32_t kRefusalMs = 400;  // How long an ignored press shows its no-entry signs.
constexpr uint32_t kGaugeMs = 1000;  // How long the brightness gauge stays after a press.

sb::Match match;
sb::Buttons buttons;
sb::Canvas canvas;

uint8_t brightnessLevel = 0;
bool gaugeOn = false;
uint32_t gaugeSince = 0;

// The part an ignored press covers with no-entry signs, None when none shows.
sb::ScorePart refusedPart = sb::ScorePart::None;
sb::Team refusedTeam = sb::Team::Left;
uint32_t refusedSince = 0;

bool splashOn = true;
uint32_t splashSince = 0;

bool animationOn = false;
uint32_t animationSince = 0;
uint32_t animationMs = 0;
// The slowest frame since the last '?' on the serial console: drawing plus sending to the display.
uint32_t slowestFrameMs = 0;

enum class Screen { Splash, Score, Gauge, ResetPrompt, Animation };
Screen shownScreen = Screen::Splash;

Screen currentScreen() {
  if (splashOn) return Screen::Splash;
  if (buttons.resetPending()) return Screen::ResetPrompt;
  if (animationOn) return Screen::Animation;
  return gaugeOn ? Screen::Gauge : Screen::Score;
}

void render(uint32_t now) {
  shownScreen = currentScreen();
  if (shownScreen == Screen::Splash) {
    sb::drawSplash(canvas, now - splashSince);
  } else if (shownScreen == Screen::ResetPrompt) {
    sb::drawResetPrompt(canvas, buttons.resetHeldMs(now), sb::kResetHoldMs);
  } else if (shownScreen == Screen::Animation) {
    sb::drawAnimation(canvas, now - animationSince);
    if (gaugeOn) sb::drawBrightnessGauge(canvas, brightnessLevel);
  } else {
    sb::drawScore(canvas, match.score(), refusedPart, refusedTeam);
    if (shownScreen == Screen::Gauge) sb::drawBrightnessGauge(canvas, brightnessLevel);
  }
  display::show(canvas);
  if (shownScreen == Screen::Animation) slowestFrameMs = max<uint32_t>(slowestFrameMs, millis() - now);
}

// Starts the animation of an accepted point or foul, drawn at random among those of its kind.
void animate(sb::Action action, const sb::Score& before, uint32_t now) {
  sb::AnimationKind kind;
  sb::Team team;
  if (!sb::animationFor(action, before, match.score(), kind, team)) return;
  // Never the one of that kind played last.
  static size_t last[2] = {SIZE_MAX, SIZE_MAX};
  size_t& previous = last[static_cast<size_t>(kind)];
  size_t index;
  do {
    index = esp_random() % sb::animationCount(kind);
  } while (index == previous);
  previous = index;
  sb::startAnimation(kind, index, team, before, match.score());
  animationOn = true;
  animationSince = now;
  animationMs = sb::animationInfo(kind, index).durationMs;
  Serial.printf("Animation %s %s\n", sb::animationInfo(kind, index).id, sb::animationInfo(kind, index).name);
}

bool applyAction(sb::Action action, uint32_t now) {
  const sb::Score before = match.score();
  if (!match.apply(action)) return false;
  animate(action, before, now);
  return true;
}

void run(sb::Command command, uint32_t now) {
  bool changed = false;
  // A command that changes the score ends the animation playing; a point or a foul starts its own.
  if (command != sb::Command::Brightness) animationOn = false;
  switch (command) {
    case sb::Command::PointLeft: changed = applyAction(sb::Action::PointLeft, now); break;
    case sb::Command::PointRight: changed = applyAction(sb::Action::PointRight, now); break;
    case sb::Command::FoulLeft: changed = applyAction(sb::Action::FoulLeft, now); break;
    case sb::Command::FoulRight: changed = applyAction(sb::Action::FoulRight, now); break;
    case sb::Command::Undo: changed = match.undo(); break;
    case sb::Command::Reset:
      changed = match.size() > 0;
      match.reset();
      splashOn = true;
      splashSince = now;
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
        Serial.printf("refresh %d Hz, %u actions, brightness %u %%, slowest animation frame %lu ms\n", display::refreshRateHz(),
                      (unsigned)match.size(), sb::kBrightnessPercents[brightnessLevel], static_cast<unsigned long>(slowestFrameMs));
        slowestFrameMs = 0;
        Serial.println("q/a: point/foul left, p/l: point/foul right, u: undo, b: brightness, R: reset");
        break;
    }
  }
}

// An ignored press shows no-entry signs, on its team's side, in place of what it would have changed.
void refuse(sb::Command command, uint32_t now) {
  // An animation is not interrupted for a refusal.
  if (animationOn) return;
  switch (command) {
    case sb::Command::PointLeft: refusedPart = sb::ScorePart::Points; refusedTeam = sb::Team::Left; break;
    case sb::Command::PointRight: refusedPart = sb::ScorePart::Points; refusedTeam = sb::Team::Right; break;
    case sb::Command::FoulLeft: refusedPart = sb::ScorePart::Fouls; refusedTeam = sb::Team::Left; break;
    case sb::Command::FoulRight: refusedPart = sb::ScorePart::Fouls; refusedTeam = sb::Team::Right; break;
    default: return;
  }
  refusedSince = now;
  render(now);
}

// The recording of that event, else the tone.
void playSound(const char* event) {
  const sounds::Sound* sound = sounds::find(event);
  if (sound) {
    audio::play(*sound);
  } else {
    audio::tone(kPressToneHz, kPressToneMs);
  }
}

// The sound of an accepted press. Reset has none: its recording plays during the hold.
void acknowledge(sb::Command command) {
  switch (command) {
    case sb::Command::PointLeft:
    case sb::Command::PointRight: playSound("point"); break;
    case sb::Command::FoulLeft:
    case sb::Command::FoulRight: playSound("foul"); break;
    case sb::Command::Undo: playSound("undo"); break;
    case sb::Command::Brightness: playSound("brightness"); break;
    case sb::Command::Reset: break;
  }
}

void pollButtons(uint32_t now) {
  static uint32_t lastDetect = 0;
  if (!expander::detected() && now - lastDetect >= kDetectMs) {
    lastDetect = now;
    expander::detect();
  }
  // Without the expander, every button reads as released.
  uint8_t pressed = 0;
  expander::read(pressed);

  sb::InputEvent events[sb::kButtonCount];
  const size_t count = buttons.poll(pressed, now, events);
  for (size_t pin = 0; pin < sb::kButtonCount; pin++) {
    if (buttons.justPressed() & (1u << pin)) {
      Serial.printf("%s pressed (P%u)\n", sb::buttonName(static_cast<sb::Button>(pin)), static_cast<unsigned>(pin));
    }
  }
  bool resetFired = false;
  for (size_t i = 0; i < count; i++) {
    if (events[i].ignored) {
      refuse(events[i].command, now);
      continue;
    }
    run(events[i].command, now);
    acknowledge(events[i].command);
    if (events[i].command == sb::Command::Reset) resetFired = true;
  }
  // The reset recording plays for as long as the hold lasts.
  static bool resetWasPending = false;
  const bool resetPending = buttons.resetPending();
  if (resetPending && !resetWasPending) playSound("reset");
  if (!resetPending && resetWasPending && !resetFired) audio::stop();
  resetWasPending = resetPending;
}

}  // namespace

void setup() {
  Serial.begin(115200);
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
  Serial.printf("Splash image shown %lu ms after boot\n", millis());
  expander::begin();
  expander::detect();
  audio::begin();
}

void loop() {
  // Sleeps between two polls, leaving the processor to the other tasks.
  delay(kPollMs);
  const uint32_t now = millis();
  pollButtons(now);
  pollSerial(now);
  if (splashOn && now - splashSince >= sb::kSplashMs) splashOn = false;
  if (animationOn && now - animationSince >= animationMs) animationOn = false;
  if (gaugeOn && now - gaugeSince >= kGaugeMs) gaugeOn = false;
  if (refusedPart != sb::ScorePart::None && now - refusedSince >= kRefusalMs) {
    refusedPart = sb::ScorePart::None;
    render(now);
  }
  // The splash, the reset prompt's bar and the animations move at every poll; the other screens change only with a command.
  const Screen screen = currentScreen();
  const bool moving = screen != Screen::Score && screen != Screen::Gauge;
  if (screen != shownScreen || moving) render(now);
}
