# Scoreboard

Firmware of an LED scoreboard for improv theatre matches (La Bulle Carrée). Deadline: 13 December 2026.

## Working rules

- Everything in the repository is in English.
- The owner never edits code. He is a senior developer, new to ESP32 and C++: explain non-obvious choices.
- Never mention the assistant in code, comments or commit messages.
- **Never commit or push without the owner's explicit order**, given for that specific work. An earlier authorisation does not carry over. This covers every file, `CLAUDE.md` included.
- When ordered to commit: small, atomic commits on `main`; short message, no body. Propose the list of commit messages first.
- This file is maintained across sessions; the remaining work is tracked in its TODO section.
- Every open question and every point still to validate lives in the last section, "Open questions", one line each, and nowhere else in this file.

## Writing rules (documentation and comments)

- One fact lives in one place. If the code or `platformio.ini` states it, do not restate it here or anywhere else.
- Describe only what exists now. No history, no "previously", no "no longer".
- A sentence must settle a doubt the reader would otherwise have; otherwise delete it. Same for code.

## Hardware

- **Board**: Waveshare ESP32-S3-RGB-Matrix (ESP32-S3, 32 MB flash, 16 MB PSRAM), plugged on the HUB75 input of module 1. Two USB-C ports: "USB" (flashing and serial, native USB CDC) and "Alim" (power only). BOOT button on GPIO0.
- **Display**: 4 outdoor P5 LED modules, 64×32 px, 320×160 mm, HUB75, ICN2038S driver, 1/8 scan. Final mounting: portrait, side by side, 64×32 cm. Chained OUT→IN with 30 cm 16-pin IDC ribbons, all modules facing the same way.
- **Power**: Mean Well LRS-200-5 (5 V / 40 A, set to 5.03 V). Two factory Y cables (modules 1-2 and 3-4). Board powered through the "Alim" USB-C via a terminal-block adapter. IEC mains inlet with switch; no other power button.
- **Buttons**: 7 momentary push buttons, dry contacts, each between a PCF8574 pin and GND (active low), with an external 4.7 kΩ pull-up to 3V3 on P0–P6; P7 is free. Front: point = green, foul = yellow, undo = white (centre). Rear: brightness and reset, black. Pin assignment: `lib/core/buttons.h`.
- **Speaker**: supplied with the board, plugs into its dedicated speaker port; gives audio feedback alongside the visual one.
- **PCF8574**: I2C expander on the board's only extension header (GND, 3V3, IO45, IO46).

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
- The repeat guard applies to point and foul buttons only: repeated undo presses walk back the history.
- Reset has its own rear button, held to confirm; undo is a short press only.
- Brightness never reaches 100 %; the level is kept in flash.
- A remote control box will wire its buttons in parallel with the front ones on P0–P4: one input can be held by two buttons at once.
- PSRAM stays uninitialised (no `BOARD_HAS_PSRAM`): nothing needs it and its boot-time init delays the first frame.

## TODO

Bench available now: 4 modules in landscape, BOOT button. PCF8574 from 3 Dec, ribbons and buttons from 5 Dec.

1. **First flash**: display driver, storage, serial console and BOOT button have never run on hardware; settle the "first flash" questions.
2. **PCF8574**: read the 7 buttons (until then only BOOT and the serial console drive the scoreboard). I2C scan at boot, clear serial message when absent, degraded mode without it. IO45/IO46 are strapping pins (IO45 = VDD_SPI voltage, IO46 = boot mode with IO0): read the VDD_SPI eFuses (`espefuse summary`) before wiring. Fallback if the board does not boot: remove the module's pull-ups, enable the internal ones after boot, 100 kHz bus.
3. **Portrait calibration** (5 Dec): test pattern per module (marked corner, arrow, module number); rotations are recorded in `kRotations` (`src/display.cpp`).
4. **Audio feedback**: drive the speaker; the sounds follow the per-button interaction table once the owner has defined it.
5. Extensions not to block: more modules.
6. **Animations**, after everything else works, 0.5–0.8 s, purely cosmetic (state changes instantly): digit flip and flash on the scoring side, foul circle filling while blinking, ↶ icon on undo, dedicated ones for the third-foul penalty point and for reset. A press during an animation speeds it up and queues the next. Ignored repeat press: discreet blink on that team's side.
7. Last, once everything works: move to a recent Arduino-ESP32 core (the library relies on internal GDMA/LCD APIs, hence the 3.3.7 pin).

## Open questions

- First flash: does the board boot with flash mode OPI?
- First flash: is the refresh rate 162 Hz (`?` on the serial console)?
- First flash: do the score and the brightness level survive a power cut?
- First flash: is the score shown in under 1 s (printed at boot)?
- First flash: does `b` on the serial console change the brightness without flicker?
- PCF8574: does it answer at address 0x20 (A0–A2 jumpers at default)?
- PCF8574: can a pull-up on IO45 change the flash voltage, given the VDD_SPI eFuses?
- PCF8574: does the board still boot with the expander wired on IO45/IO46?
- Portrait: which rotation does each module need?
- Portrait: why does the frame's vertical edge show on the wrong side on modules 1 and 4 in landscape?
- Owner to validate: digit style, once assembled.
- Owner to validate: reset prompt (`preview/reset_prompt.bmp`) and brightness gauge (`preview/brightness_*.bmp`).
- Owner to validate: on-screen text in French ("Nouveau match ?") in an English repository.
- Owner to validate: is a repeat guard set at compile time (`kRepeatGuardMs`) configurable enough?
- The rear buttons give their feedback on the front of the display: can whoever presses them see it?
- Interactions: for each button, what happens in terms of score or foul change, system state change, visual feedback and audio feedback?
- Speaker: which sounds, on which events (a click on every press, others)?
