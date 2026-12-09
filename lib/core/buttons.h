#pragma once

#include <cstddef>
#include <cstdint>

namespace sb {

// Values are the expander pin numbers (docs/HARDWARE.md).
enum class Button : uint8_t { FoulLeft, PointLeft, Undo, PointRight, FoulRight, Brightness, Reset };
constexpr size_t kButtonCount = 7;

// Short upper-case name, for the serial console and the hardware test screen.
const char* buttonName(Button button);

// What any input source (buttons, serial console, remote) asks the scoreboard to do.
enum class Command : uint8_t { PointLeft, PointRight, FoulLeft, FoulRight, Undo, Brightness, Reset };

constexpr uint32_t kDebounceMs = 25;
// A second press on the same point/foul button within this delay is ignored. 0 disables the guard.
constexpr uint32_t kRepeatGuardMs = 500;
// The reset button fires once held this long; released earlier, it does nothing. The length of
// the reset recording, which plays during the hold.
constexpr uint32_t kResetHoldMs = 1700;

struct InputEvent {
  Command command;
  bool ignored;  // Dropped by the repeat guard; reported so the display can acknowledge it.
};

// Turns raw button levels into commands. Call poll() every ~10 ms.
class Buttons {
 public:
  // pressedMask: bit n set = Button n is down. Writes at most kButtonCount events, returns the count.
  size_t poll(uint8_t pressedMask, uint32_t nowMs, InputEvent* events);

  // Bit n set = a press of Button n was registered by the latest poll(), accepted or not.
  uint8_t justPressed() const { return justPressed_; }

  // True while the reset button is down and has not fired yet.
  bool resetPending() const;
  // How long the reset button has been held; meaningful while resetPending().
  uint32_t resetHeldMs(uint32_t nowMs) const { return nowMs - resetDownAt_; }

 private:
  struct State {
    bool raw = false;
    bool down = false;
    bool accepted = false;  // acceptedAt is meaningful
    uint32_t rawSince = 0;
    uint32_t acceptedAt = 0;
  };
  State states_[kButtonCount];
  uint8_t justPressed_ = 0;
  uint32_t resetDownAt_ = 0;
  bool resetFired_ = false;
};

}  // namespace sb
