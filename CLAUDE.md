# Scoreboard

## Working rules

- Everything in the repository is in English.
- The owner never edits code. He is a senior developer, new to ESP32 and C++: explain non-obvious choices.
- Never mention the assistant in code, comments or commit messages.
- **Never commit or push without the owner's explicit order**, given for that specific work. An earlier authorisation does not carry over. This covers every file, `CLAUDE.md` included.
- When ordered to commit: small, atomic commits on `main`; short message, no body. Propose the list of commit messages first.
- The firmware version is `kFirmwareVersion` in `lib/core/version.h`, and nowhere else. It reads `major.minor`. When the owner orders to increment it, add one to the minor there; the major changes only when he says so, and the minor then returns to 0.
- The owner cuts a GitHub release once he has validated a set of changes; each release carries a version above the previous release's. When he validates a set of changes or mentions a release, remind him to increment the version first if it still equals the previous release's.
- This file is maintained across sessions; the remaining work, every open question and every point still to validate live in its last section, "TODO", one item each, and nowhere else in this file.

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
- `.venv/bin/pio run -e hwtest -t upload`: builds and flashes the hardware test firmware (SYS-012 to SYS-015).
- `python3 tools/make_font.py`: regenerates the digit font.
- `python3 tools/make_splash.py`: converts `assets/splash.png` into `lib/core/splash_image.cpp`.
- `python3 tools/make_animations.py`: renders every animation to GIFs and a page, `preview/animations/index.html`; with `right`, for the right team and two-digit scores.
- `python3 tools/make_sounds.py`: converts the recordings of `sounds/` into `src/sounds.cpp`.

## TODO

1. Last, once everything works: move to a recent Arduino-ESP32 core (the panel library pins it).
2. **LED flashes**: the display flashes when the board restarts after a flash, at power-on and at power-off. Find whether software can prevent them and whether they can harm the modules.
3. Owner to validate: every `Draft` requirement of `docs/specs/REQUIREMENTS.md`.
4. Remote control box: its buttons wired in parallel with the front ones, on P0–P4 of the expander.
