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

## Requirement-driven development

`docs/specs/REQUIREMENTS.md` is the single source of truth for what the scoreboard does; `docs/specs/CLAUDE.md` rules how requirements are written. For every development or change the owner asks:

1. Read the requirements and list, by ID, those the request touches.
2. Tell the owner which requirements the request contradicts and which it departs from or extends.
3. Propose the requirement update (added, modified, deleted) that makes the set match the request. A contradiction with an `Approved` or `Verified` requirement waits for the owner's answer before any code; anything else is written as `Draft` and implemented in the same iteration.
4. Implement, with the test each touched requirement names as its verification.

The work is done when every touched requirement is listed in the answer with its status and its verification result.

## Writing rules (documentation and comments)

- One fact lives in one place. If the code or `platformio.ini` states it, do not restate it here or anywhere else.
- What the scoreboard does lives in `docs/specs/REQUIREMENTS.md` and only there. This file holds only what `docs/` does not state: working rules, build commands, remaining work, open questions.
- Describe only what exists now. No history, no "previously", no "no longer".
- A sentence must settle a doubt the reader would otherwise have; otherwise delete it. Same for code.

## Documentation

- `docs/HARDWARE.md`: every component, its ratings, wiring and the bench power-on order. Hardware facts live only there.
- `docs/SOFTWARE.md`: language, toolchain and libraries, with their versions and the environment setup. Version facts live only there.
- `docs/specs/`: the requirements and their writing rules (see above).

## Build

PlatformIO runs from `.venv`.

- `.venv/bin/pio test -e native`: unit tests of `lib/core` on the host.
- `.venv/bin/pio run -e preview -t exec`: renders sample screens to `preview/*.bmp`.
- `.venv/bin/pio run -e scoreboard -t upload`: builds and flashes.
- `python3 tools/make_font.py`: regenerates the digit font.

`lib/core` is plain C++ with no Arduino dependency, so it runs on the host. `lib/hub75_waveshare` is Waveshare's copy of the library, unmodified.

## Decisions

- The score is centred in its zone: the units digit moves when the tens digit appears.
- A remote control box will double the front buttons: one input can be held by two buttons at once.
- PSRAM stays uninitialised (no `BOARD_HAS_PSRAM`): nothing needs it and its boot-time init delays the first frame.

## TODO

Bench available now: 4 modules in landscape, BOOT button, I2C expander and the 7 buttons wired.

1. **First flash**: display driver, storage, serial console and BOOT button have never run on hardware; settle the "first flash" questions.
2. **I2C expander**: read the 7 buttons through it (INP-015, SYS-005 to SYS-012); the button order of `lib/core/buttons.h` differs from the wiring. Until then only BOOT and the serial console drive the scoreboard. Read the VDD_SPI eFuses (`espefuse summary`) before the first power-on with the expander wired.
3. **Portrait calibration** (5 Dec): test pattern per module (marked corner, arrow, module number); rotations are recorded in `kRotations` (`src/display.cpp`).
4. **Audio feedback**: drive the speaker; the sounds follow the per-button interaction table once the owner has defined it.
5. Extensions not to block: more modules.
6. **Animations**, after everything else works, 0.5–0.8 s, purely cosmetic (state changes instantly): digit flip and flash on the scoring side, foul circle filling while blinking, ↶ icon on undo, dedicated ones for the third-foul penalty point and for reset. A press during an animation speeds it up and queues the next. Ignored repeat press: discreet blink on that team's side.
7. Last, once everything works: move to a recent Arduino-ESP32 core (the panel library pins it).

## Open questions

- First flash: does the board boot with flash mode OPI?
- First flash: is the refresh rate 162 Hz (`?` on the serial console)?
- First flash: do the score and the brightness level survive a power cut?
- First flash: is the score shown in under 1 s (printed at boot)?
- First flash: does `b` on the serial console change the brightness without flicker?
- I2C expander: does it answer at its expected address?
- I2C expander: can its pull-up on the VDD_SPI strapping pin change the flash voltage, given the eFuses?
- I2C expander: does the board still boot with it wired on the strapping pins?
- Portrait: which rotation does each module need?
- Portrait: why does the frame's vertical edge show on the wrong side on modules 1 and 4 in landscape?
- Owner to validate: every `Draft` requirement of `docs/specs/REQUIREMENTS.md`.
- Owner to validate: the 100 ms display response time of DSP-005, a value the code does not state.
- Owner to validate: digit style, once assembled.
- Owner to validate: reset prompt (`preview/reset_prompt.bmp`) and brightness gauge (`preview/brightness_*.bmp`).
- Owner to validate: on-screen text in French ("Nouveau match ?") in an English repository.
- The rear buttons give their feedback on the front of the display: can whoever presses them see it?
- Interactions: for each button, what happens in terms of score or foul change, system state change, visual feedback and audio feedback?
- Speaker: which sounds, on which events (a click on every press, others)?
- Hardware: which exact references (and product pages) for the LED modules, buttons, mains inlet and USB-C adapter?
- Hardware: how many terminals per button, and is there a fuse (rating) on the mains inlet?
- Ignored repeat press: where, how and for how long does the discreet blink show?
- Animations: what does each one show and last, the new-match one included, and how much does a press speed up the one playing?
- Expander: what should happen when it stops answering after it was detected?
- Button test mode: do presses still change the match?
