# Hardware

Every hardware fact of the scoreboard lives here. A component without a link has no known product reference.

## Components

| Component | Qty | Model | Key ratings | Product page |
|---|---|---|---|---|
| Controller board | 1 | Waveshare ESP32-S3-RGB-Matrix | ESP32-S3, 32 MB flash, 16 MB PSRAM | [docs.waveshare.com](https://docs.waveshare.com/ESP32-S3-RGB-Matrix) |
| LED module | 4 | Outdoor P5, HUB75, ICN2038S driver | 64×32 px, 320×160 mm, 1/8 scan | |
| Power supply | 1 | Mean Well LRS-200-5 | 5 V / 40 A (200 W), set to 5.03 V | [digikey.ca](https://www.digikey.ca/en/products/detail/mean-well-usa-inc/LRS-200-5/7705029) |
| I2C expander | 1 | PCF8574 module | 8 quasi-bidirectional I/O | [ti.com](https://www.ti.com/product/PCF8574) |
| Push button | 7 | Momentary, dry contact | | |
| Pull-up resistor | 7 | 4.7 kΩ | | |
| Speaker | 1 | Supplied with the controller board | | |
| HUB75 ribbon | 3 | 16-pin IDC, 30 cm | | |
| Module power cable | 2 | Factory Y cable | | |
| Mains inlet | 1 | IEC, with switch | | |
| USB-C terminal-block adapter | 1 | | | |

## Controller board

- Plugged on the HUB75 input of module 1.
- Two USB-C ports: "USB" (flashing and serial, native USB CDC) and "Alim" (power only).
- BOOT button on GPIO0.
- Dedicated speaker port.
- One extension header: GND, 3V3, IO45, IO46. Both IOs are ESP32-S3 strapping pins: IO45 selects the VDD_SPI voltage, IO46 selects the boot mode together with IO0.
- HUB75 pin assignment: `src/display.cpp`.

## Display

- Final mounting: portrait, side by side, 64×32 cm, all modules facing the same way.
- Chained OUT→IN with the ribbons.

## Power

- The power supply feeds the modules through the two Y cables (modules 1-2 and 3-4).
- The board is powered through its "Alim" USB-C port via the terminal-block adapter.
- The mains inlet switch is the only power button.

### Safety

Power-on order on the bench: mains first, then USB. Power-off: USB first, then mains. A board powered by USB with the panels off back-feeds the modules through the HUB75 lines.

## Buttons

- Each button sits between an expander pin and GND (active low), with a pull-up resistor to 3V3 on P0–P6; P7 is free.
- Front: point = green, foul = yellow, undo = white (centre). Rear: brightness and reset, black.
- Pin assignment: `lib/core/buttons.h`.
- A remote control box will wire its buttons in parallel with the front ones on P0–P4.

## I2C expander

- Wired on the board's extension header.
- Expected address 0x20 (A0–A2 jumpers at default).
- Fallback if the board does not boot with it wired: remove the module's pull-ups, enable the ESP32's internal ones after boot, run the bus at 100 kHz.
