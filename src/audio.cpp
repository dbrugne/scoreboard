#include "audio.h"

#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>

#include <cmath>
#include <cstring>

namespace audio {
namespace {

constexpr int kSdaPin = 47;
constexpr int kSclPin = 48;
constexpr uint32_t kBusHz = 400000;
constexpr uint8_t kCodecAddress = 0x18;
constexpr int kMclkPin = 12;
constexpr int kBclkPin = 43;
constexpr int kLrckPin = 38;
constexpr int kDataPin = 21;
constexpr int kAmplifierPin = 11;  // Active high.

// The codec's clock dividers below are those of this rate with a master clock 256 times faster.
constexpr uint32_t kSampleRate = 48000;
constexpr uint8_t kCodecVolume = 0xBF;  // 0 dB; the register runs from -95.5 dB (0x00) to +32 dB (0xFF).
constexpr int16_t kAmplitude = 8000;    // Of the tone, out of 32767.
constexpr uint32_t kFadeSamples = kSampleRate / 200;  // 5 ms ramps: a tone cut dead clicks.

// The codec sits on the second I2C bus; the first one is the expander's.
TwoWire& bus = Wire1;
I2SClass i2s;

bool writeReg(uint8_t reg, uint8_t value) {
  bus.beginTransmission(kCodecAddress);
  bus.write(reg);
  bus.write(value);
  return bus.endTransmission() == 0;
}

uint8_t readReg(uint8_t reg) {
  bus.beginTransmission(kCodecAddress);
  bus.write(reg);
  bus.endTransmission(false);
  bus.requestFrom(kCodecAddress, static_cast<uint8_t>(1));
  return bus.available() ? bus.read() : 0;
}

// Register sequence of Waveshare's 09_Music_Player example: reset, clocks from MCLK, 16-bit
// samples, DAC powered and routed to the output.
bool configureCodec() {
  bool ok = writeReg(0x00, 0x1F);
  delay(20);
  ok &= writeReg(0x00, 0x00);
  ok &= writeReg(0x00, 0x80);
  ok &= writeReg(0x01, 0x3F);
  ok &= writeReg(0x02, readReg(0x02));
  ok &= writeReg(0x03, 0x10);
  ok &= writeReg(0x04, 0x10);
  ok &= writeReg(0x05, 0x00);
  ok &= writeReg(0x06, (readReg(0x06) & 0xC0) | 0x03);
  ok &= writeReg(0x07, readReg(0x07) & 0xC0);
  ok &= writeReg(0x08, 0xFF);
  ok &= writeReg(0x09, readReg(0x09) | 0x0C);
  ok &= writeReg(0x0A, readReg(0x0A) | 0x0C);
  ok &= writeReg(0x0D, 0x01);
  ok &= writeReg(0x0E, 0x02);
  ok &= writeReg(0x12, 0x00);
  ok &= writeReg(0x13, 0x10);
  ok &= writeReg(0x1C, 0x6A);
  ok &= writeReg(0x37, 0x08);
  ok &= writeReg(0x32, kCodecVolume);
  return ok;
}

// Either a recording (samples set) or a sine tone.
struct Request {
  const int16_t* samples;
  uint32_t count;
  uint16_t frequencyHz;
  uint16_t durationMs;
};
// One request waits at most. Null until begin() succeeds.
QueueHandle_t pending = nullptr;

constexpr size_t kChunk = 256;
int16_t frames[kChunk * 2];  // Stereo: the codec plays the left slot, both carry the sample.

void send(size_t count) { i2s.write(reinterpret_cast<const uint8_t*>(frames), count * 2 * sizeof(int16_t)); }

void playTone(const Request& request) {
  const uint32_t total = kSampleRate * request.durationMs / 1000;
  for (uint32_t done = 0; done < total;) {
    const size_t count = total - done < kChunk ? total - done : kChunk;
    for (size_t i = 0; i < count; i++) {
      const uint32_t n = done + i;
      const uint32_t edge = n < total - n ? n : total - n;
      const float gain = edge < kFadeSamples ? static_cast<float>(edge) / kFadeSamples : 1.0f;
      const int16_t sample = static_cast<int16_t>(kAmplitude * gain * sinf(2.0f * static_cast<float>(M_PI) * request.frequencyHz * n / kSampleRate));
      frames[2 * i] = sample;
      frames[2 * i + 1] = sample;
    }
    send(count);
    done += count;
  }
}

// Recordings are stored at half the link's rate: each sample goes out twice.
void playRecording(const Request& request) {
  constexpr size_t kRepeat = kSampleRate / sounds::kSampleRate;
  for (uint32_t done = 0; done < request.count;) {
    // A newer request cuts a recording short: a long one must not delay the next press.
    if (uxQueueMessagesWaiting(pending) != 0) return;
    const size_t count = request.count - done < kChunk / kRepeat ? request.count - done : kChunk / kRepeat;
    for (size_t i = 0; i < count * kRepeat; i++) {
      const int16_t sample = request.samples[done + i / kRepeat];
      frames[2 * i] = sample;
      frames[2 * i + 1] = sample;
    }
    send(count * kRepeat);
    done += count;
  }
}

// Blocks for the length of the sound: runs in its own task, off the loop that reads the buttons.
// The link sends silence by itself once the sound has ended.
void play(const Request& request) {
  if (request.samples) {
    playRecording(request);
  } else {
    playTone(request);
  }
}

void task(void*) {
  Request request;
  for (;;) {
    if (xQueueReceive(pending, &request, portMAX_DELAY) == pdTRUE) play(request);
  }
}

}  // namespace

bool begin() {
  pinMode(kAmplifierPin, OUTPUT);
  digitalWrite(kAmplifierPin, LOW);
  bus.begin(kSdaPin, kSclPin, kBusHz);
  bus.beginTransmission(kCodecAddress);
  if (bus.endTransmission() != 0) {
    Serial.println("Audio codec does not answer");
    return false;
  }
  // The codec derives its clocks from MCLK: the audio link starts first.
  i2s.setPins(kBclkPin, kLrckPin, kDataPin, -1, kMclkPin);
  if (!i2s.begin(I2S_MODE_STD, kSampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("Audio link failed to start");
    return false;
  }
  if (!configureCodec()) {
    Serial.println("Audio codec refused its configuration");
    return false;
  }
  // The amplifier stays on for good. It takes a moment to settle after it is enabled: switched
  // on with each sound, it swallowed most of a 0.25 s recording, which came out faint and
  // unrecognisable, while a 1.7 s one seemed fine. It gives no hiss when idle.
  digitalWrite(kAmplifierPin, HIGH);
  pending = xQueueCreate(1, sizeof(Request));
  xTaskCreate(task, "audio", 4096, nullptr, 1, nullptr);
  return true;
}

void tone(uint16_t frequencyHz, uint16_t durationMs) {
  if (!pending) return;
  const Request request{nullptr, 0, frequencyHz, durationMs};
  xQueueOverwrite(pending, &request);
}

void play(const sounds::Sound& sound) {
  if (!pending) return;
  const Request request{sound.samples, static_cast<uint32_t>(sound.count), 0, 0};
  xQueueOverwrite(pending, &request);
}

// A zero-length tone: it takes the place of the sound that plays.
void stop() { tone(0, 0); }

}  // namespace audio
