#pragma once

#include <cstddef>
#include <cstdint>

namespace sb {

// Values are the PCF8574 pin numbers.
enum class Button : uint8_t { PointLeft, FoulLeft, Undo, FoulRight, PointRight };
constexpr size_t kButtonCount = 5;

// What any input source (front buttons, serial console, remote) asks the scoreboard to do.
enum class Command : uint8_t { PointLeft, PointRight, FoulLeft, FoulRight, Undo, Reset };

constexpr uint32_t kDebounceMs = 25;
// A second press on the same point/foul button within this delay is ignored. 0 disables the guard.
constexpr uint32_t kRepeatGuardMs = 1500;
// Undo button: released before kHoldMs = undo; held until kResetMs = reset; in between = nothing.
constexpr uint32_t kHoldMs = 1000;
constexpr uint32_t kResetMs = 4000;

struct InputEvent {
  Command command;
  bool ignored;  // Dropped by the repeat guard; reported so the display can acknowledge it.
};

// Turns raw button levels into commands. Call poll() every ~10 ms.
class Buttons {
 public:
  // pressedMask: bit n set = Button n is down. Writes at most kButtonCount events, returns the count.
  size_t poll(uint8_t pressedMask, uint32_t nowMs, InputEvent* events);

  // How long the undo button has been held, 0 when it is up or the reset has fired.
  uint32_t undoHeldMs(uint32_t nowMs) const;

 private:
  struct State {
    bool raw = false;
    bool down = false;
    bool accepted = false;  // acceptedAt is meaningful
    uint32_t rawSince = 0;
    uint32_t acceptedAt = 0;
  };
  State states_[kButtonCount];
  uint32_t undoDownAt_ = 0;
  bool resetFired_ = false;
};

}  // namespace sb
