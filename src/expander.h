#pragma once

#include <cstdint>

// The I2C expander the buttons are wired to (docs/HARDWARE.md).
namespace expander {

// Starts the I2C bus and prints every address that answers on the serial console.
void begin();
// Looks for the expander, at its default address first, and prints the outcome. Returns false when absent.
bool detect();
bool detected();
// pressedMask: bit n set = the button on pin n is down. Returns false, and forgets the expander
// until the next detect(), when it does not answer.
bool read(uint8_t& pressedMask);

}  // namespace expander
