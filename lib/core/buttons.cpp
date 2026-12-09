#include "buttons.h"

namespace sb {

namespace {

constexpr size_t kReset = static_cast<size_t>(Button::Reset);

struct Press {
  Command command;
  bool guarded;  // Subject to the repeat guard.
};
// What a press does, per button; the reset button is handled apart.
constexpr Press kPresses[kReset] = {
    {Command::FoulLeft, true},   {Command::PointLeft, true}, {Command::Undo, false},
    {Command::PointRight, true}, {Command::FoulRight, true}, {Command::Brightness, false},
};

constexpr const char* kNames[kButtonCount] = {"FOUL L", "POINT L", "UNDO", "POINT R", "FOUL R", "BRIGHT", "RESET"};

}  // namespace

const char* buttonName(Button button) { return kNames[static_cast<size_t>(button)]; }

size_t Buttons::poll(uint8_t pressedMask, uint32_t nowMs, InputEvent* events) {
  size_t count = 0;
  justPressed_ = 0;
  for (size_t i = 0; i < kButtonCount; i++) {
    State& s = states_[i];
    const bool raw = pressedMask & (1u << i);
    if (raw != s.raw) {
      s.raw = raw;
      s.rawSince = nowMs;
    }
    const bool edge = s.raw != s.down && nowMs - s.rawSince >= kDebounceMs;
    if (edge) s.down = s.raw;
    if (edge && s.down) justPressed_ |= 1u << i;

    if (i == kReset) {
      if (edge && s.down) {
        resetDownAt_ = nowMs;
        resetFired_ = false;
      } else if (resetPending() && resetHeldMs(nowMs) >= kResetHoldMs) {
        resetFired_ = true;
        events[count++] = {Command::Reset, false};
      }
    } else if (edge && s.down) {
      const bool ignored = kPresses[i].guarded && s.accepted && nowMs - s.acceptedAt < kRepeatGuardMs;
      if (!ignored) {
        s.accepted = true;
        s.acceptedAt = nowMs;
      }
      events[count++] = {kPresses[i].command, ignored};
    }
  }
  return count;
}

bool Buttons::resetPending() const { return states_[kReset].down && !resetFired_; }

}  // namespace sb
