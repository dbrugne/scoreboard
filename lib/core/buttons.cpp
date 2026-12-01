#include "buttons.h"

namespace sb {

namespace {

constexpr size_t kUndo = static_cast<size_t>(Button::Undo);

constexpr Command kCommands[kButtonCount] = {
    Command::PointLeft, Command::FoulLeft, Command::Undo, Command::FoulRight, Command::PointRight,
};

}  // namespace

size_t Buttons::poll(uint8_t pressedMask, uint32_t nowMs, InputEvent* events) {
  size_t count = 0;
  for (size_t i = 0; i < kButtonCount; i++) {
    State& s = states_[i];
    const bool raw = pressedMask & (1u << i);
    if (raw != s.raw) {
      s.raw = raw;
      s.rawSince = nowMs;
    }
    const bool edge = s.raw != s.down && nowMs - s.rawSince >= kDebounceMs;
    if (edge) s.down = s.raw;

    if (i == kUndo) {
      if (edge && s.down) {
        undoDownAt_ = nowMs;
        resetFired_ = false;
      } else if (edge && !resetFired_ && nowMs - undoDownAt_ < kHoldMs) {
        events[count++] = {Command::Undo, false};
      } else if (s.down && !resetFired_ && nowMs - undoDownAt_ >= kResetMs) {
        resetFired_ = true;
        events[count++] = {Command::Reset, false};
      }
    } else if (edge && s.down) {
      const bool ignored = s.accepted && nowMs - s.acceptedAt < kRepeatGuardMs;
      if (!ignored) {
        s.accepted = true;
        s.acceptedAt = nowMs;
      }
      events[count++] = {kCommands[i], ignored};
    }
  }
  return count;
}

uint32_t Buttons::undoHeldMs(uint32_t nowMs) const {
  if (!states_[kUndo].down || resetFired_) return 0;
  return nowMs - undoDownAt_;
}

}  // namespace sb
