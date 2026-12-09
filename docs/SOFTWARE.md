# Software

`platformio.ini` and `lib/hub75_waveshare/library.json` enforce the pinned versions.

## Languages

| Language | Version | Used for |
|---|---|---|
| C++ | C++17 on the host; the Arduino core's default on the board | Firmware, tests, preview |
| Python | 3.14 (the platform rejects 3.15) | PlatformIO, `tools/make_*.py` |

## Toolchain

| Tool | Version | Role |
|---|---|---|
| PlatformIO Core | 6.2.0 | Build, flash, test runner; installed in `.venv` |
| pioarduino platform-espressif32 | 55.03.37 | PlatformIO platform for the board |
| Arduino-ESP32 core | 3.3.7 | Framework; the version the HUB75 library is validated against |
| ESP-IDF (bundled in the core) | 5.5.0 | SDK under the Arduino core |
| xtensa-esp-elf GCC | 14.2.0 | Board compiler |
| esptool | 5.1.2 | Flashing |
| PlatformIO native platform | 1.2.1 | Host builds (tests, preview) with the host's compiler |
| ffmpeg | Not pinned | Image, GIF and audio conversion in `tools/make_splash.py`, `make_animations.py`, `make_sounds.py` |

Setup: `python3.14 -m venv .venv && .venv/bin/pip install platformio`.

## Libraries

| Library | Version | Role |
|---|---|---|
| `lib/hub75_waveshare` (ESP32-HUB75-MatrixPanel-DMA) | Waveshare's copy, unmodified | LED panel driver; relies on the core's internal GDMA/LCD APIs |
| Adafruit GFX Library | 2.0.0 | Dependency of the panel driver |
| Adafruit BusIO | 1.17.4 | Dependency of Adafruit GFX |
| Preferences (bundled in the core) | 3.3.7 | Flash storage (NVS) |
| Unity | 2.6.1 | Unit tests on the host |
