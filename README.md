# Scoreboard

Firmware of an LED scoreboard for improv theatre matches, built for La Bulle Carrée. Seven buttons drive a 128×64 LED display: points and fouls for each team, undo, brightness, new match.

## Getting started

```sh
python3.14 -m venv .venv && .venv/bin/pip install platformio
.venv/bin/pio test -e native              # unit tests, on the host
.venv/bin/pio run -e scoreboard -t upload # build and flash the board
```

## Documentation

- [`docs/specs/REQUIREMENTS.md`](docs/specs/REQUIREMENTS.md): what the scoreboard does.
- [`docs/HARDWARE.md`](docs/HARDWARE.md): components, wiring, bench power-on order.
- [`docs/SOFTWARE.md`](docs/SOFTWARE.md): toolchain and library versions, environment setup.
- [`CLAUDE.md`](CLAUDE.md): working rules, build commands, remaining work.

## Layout

- `src/`: the firmware, tied to the board.
- `lib/core/`: match logic and drawing, plain C++ that also runs on the host.
- `test/`: unit tests of `lib/core`.
- `tools/`: host tools that generate the font, the sounds, the splash image and the previews.
