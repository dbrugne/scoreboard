#include "expander.h"

#include <Arduino.h>
#include <Wire.h>

#include "buttons.h"

namespace expander {

namespace {

constexpr int kSdaPin = 45;
constexpr int kSclPin = 46;
constexpr uint32_t kBusHz = 100000;
// The address jumpers select one of these; the first is the default.
constexpr uint8_t kFirstAddress = 0x20;
constexpr uint8_t kLastAddress = 0x27;
constexpr uint8_t kButtonPins = (1u << sb::kButtonCount) - 1;

uint8_t address = 0;  // 0 = not detected.

bool answers(uint8_t candidate) {
  Wire.beginTransmission(candidate);
  return Wire.endTransmission() == 0;
}

}  // namespace

void begin() {
  Wire.begin(kSdaPin, kSclPin, kBusHz);
  Serial.print("I2C addresses answering:");
  for (uint8_t candidate = 0x08; candidate < 0x78; candidate++) {
    if (answers(candidate)) Serial.printf(" 0x%02X", candidate);
  }
  Serial.println();
}

bool detect() {
  address = 0;
  for (uint8_t candidate = kFirstAddress; candidate <= kLastAddress && address == 0; candidate++) {
    if (answers(candidate)) address = candidate;
  }
  if (address == 0) {
    Serial.println("Expander not detected: the buttons are not read");
    return false;
  }
  // A pin reads its button only once a 1 has been written to it.
  Wire.beginTransmission(address);
  Wire.write(0xFF);
  if (Wire.endTransmission() != 0) {
    address = 0;
    return false;
  }
  Serial.printf("Expander detected at 0x%02X%s\n", address, address == kFirstAddress ? "" : " (not the default address)");
  return true;
}

bool detected() { return address != 0; }

bool read(uint8_t& pressedMask) {
  if (address == 0) return false;
  if (Wire.requestFrom(address, static_cast<uint8_t>(1)) != 1) {
    address = 0;
    Serial.println("Expander stopped answering");
    return false;
  }
  // Active low.
  pressedMask = ~Wire.read() & kButtonPins;
  return true;
}

}  // namespace expander
