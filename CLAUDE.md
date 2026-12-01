# Scoreboard

Firmware of an LED scoreboard for improv theatre matches (La Bulle Carrée). Deadline: 13 December 2026.

## Working rules

- Everything in the repository is in English.
- The owner never edits code. He is a senior developer, new to ESP32 and C++: explain non-obvious choices.
- Never mention the assistant in code, comments or commit messages.
- **Never commit or push without the owner's explicit order**, given for that specific work. An earlier authorisation does not carry over. This covers every file, `CLAUDE.md` included.
- When ordered to commit: small, atomic commits on `main`; short message, no body. Propose the list of commit messages first.
- This file is maintained across sessions; the remaining work is tracked in its TODO section.

## Writing rules (documentation and comments)

- One fact lives in one place. If the code or `platformio.ini` states it, do not restate it here or anywhere else.
- Describe only what exists now. No history, no "previously", no "no longer".
- A sentence must settle a doubt the reader would otherwise have; otherwise delete it. Same for code.

## Hardware

- **Board**: Waveshare ESP32-S3-RGB-Matrix (ESP32-S3, 32 MB flash, 16 MB PSRAM), plugged on the HUB75 input of module 1. Two USB-C ports: "USB" (flashing and serial, native USB CDC) and "Alim" (power only). BOOT button on GPIO0.
- **Display**: 4 outdoor P5 LED modules, 64×32 px, 320×160 mm, HUB75, ICN2038S driver, 1/8 scan. Final mounting: portrait, side by side, 64×32 cm. Chained OUT→IN with 30 cm 16-pin IDC ribbons, all modules facing the same way.
- **Power**: Mean Well LRS-200-5 (5 V / 40 A, set to 5.03 V). Two factory Y cables (modules 1-2 and 3-4). Board powered through the "Alim" USB-C via a terminal-block adapter. IEC mains inlet with switch; no other power button.
- **Buttons**: 5 momentary push buttons, dry contacts, each between a PCF8574 pin and GND (active low), with an external 4.7 kΩ pull-up to 3V3 on P0–P4. Colours: point = green, foul = yellow, undo = white (centre). Pin assignment: `lib/core/buttons.h`.
- **PCF8574**: I2C expander on the board's only extension header (GND, 3V3, IO45, IO46). Expected address 0x20 (A0–A2 jumpers at default).

### Safety

Power-on order on the bench: mains first, then USB. Power-off: USB first, then mains. A board powered by USB with the panels off back-feeds the modules through the HUB75 lines.

## Build

PlatformIO runs from `.venv` (Python 3.14; the platform rejects 3.15): `python3.14 -m venv .venv && .venv/bin/pip install platformio`.

- `.venv/bin/pio test -e native`: unit tests of `lib/core` on the host.
- `.venv/bin/pio run -e preview -t exec`: renders sample screens to `preview/*.bmp`.
- `.venv/bin/pio run -e scoreboard -t upload`: builds and flashes.
- `python3 tools/make_font.py`: regenerates the digit font.

`lib/core` is plain C++ with no Arduino dependency, so it runs on the host. `lib/hub75_waveshare` is Waveshare's copy of the library, unmodified.

## Decisions

- Score capped at 19, centred in its zone (the units digit moves when the tens digit appears).
- Reset erases the match; nothing is archived.
- The third-foul penalty point cannot be disabled.
- The repeat guard applies to point and foul buttons only, so undo can be pressed repeatedly.
- PSRAM stays uninitialised (no `BOARD_HAS_PSRAM`): nothing needs it and its boot-time init delays the first frame.

## TODO

Bench available now: 4 modules in landscape, BOOT button. PCF8574 from 3 Dec, ribbons and buttons from 5 Dec.

1. **First flash** (untested on hardware: display driver, storage, serial console, BOOT button): the board boots with flash mode OPI; refresh rate is 162 Hz (`?` on the serial console); the score survives a power cut; score shown in under 1 s (printed at boot).
2. **Undo hold screen**: from 1 s, progress bar and "New match?"; reset at 4 s.
3. **Layout**: digit style to be challenged by the owner once assembled.
4. **PCF8574** (3 Dec): I2C scan at boot, clear serial message when absent, degraded mode without it. IO45/IO46 are strapping pins (IO45 = VDD_SPI voltage, IO46 = boot mode with IO0): before wiring, read the VDD_SPI eFuses (`espefuse summary`) to know whether a pull-up on IO45 can change the flash voltage. Fallback if the board does not boot: remove the module's pull-ups, enable the internal ones after boot, 100 kHz bus.
5. **Portrait calibration** (5 Dec): test pattern per module (marked corner, arrow, module number) to find each module's rotation, recorded in `kRotations` (`src/display.cpp`). In landscape, the frame's vertical edge shows on the wrong side on modules 1 and 4: investigate here.
6. Brightness: configurable; manual adjustment from the panel is a possible extension (one more button).
7. Extensions not to block: more modules.
8. **Animations**, after everything else works, 0.5–0.8 s, purely cosmetic (state changes instantly): digit flip and flash on the scoring side, foul circle filling while blinking, ↶ icon on undo, dedicated ones for the third-foul penalty point and for reset. A press during an animation speeds it up and queues the next. Ignored repeat press: discreet blink on that team's side.
9. Last, once everything works: move to a recent Arduino-ESP32 core (the library relies on internal GDMA/LCD APIs, hence the 3.3.7 pin).
