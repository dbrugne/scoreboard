# Hardware

A component without a link has no known product reference.

## Components

| Component | Qty | Model | Key ratings | Product page |
|---|---|---|---|---|
| Controller board | 1 | Waveshare ESP32-S3-RGB-Matrix | ESP32-S3, 32 MB flash, 16 MB PSRAM | [docs.waveshare.com](https://docs.waveshare.com/ESP32-S3-RGB-Matrix) |
| LED module | 4 | Outdoor P5, HUB75, ICN2038S driver, P5-320x160-8S-1921 | 64×32 px, 320×160 mm, 1/8 scan | [aliexpress.com](https://fr.aliexpress.com/item/1005010560338789.html) |
| Power supply | 1 | Mean Well LRS-200-5 | 5 V / 40 A (200 W), set to 5.03 V | [digikey.ca](https://www.digikey.ca/en/products/detail/mean-well-usa-inc/LRS-200-5/7705029) |
| I2C expander | 1 | PCF8574 module | 8 quasi-bidirectional I/O | [amazon.fr](https://www.amazon.fr/dp/B07S9NDR3W); chip: [ti.com](https://www.ti.com/product/PCF8574) |
| Push button | 7 | Momentary, dry contact: 2 green, 2 yellow, 1 white, 1 black, 1 red | | |
| Pull-up resistor | 7 | 1 kΩ | | |
| Speaker | 1 | Supplied with the controller board | 8 Ω, 5 W | |
| HUB75 ribbon | 3 | 16-pin IDC, 30 cm | | |
| Module power cable | 2 | Factory Y cable | | |
| Mains inlet | 1 | IEC 320 C14, with lit switch and fuse holder | 6 A at 250 V AC; fitted with an F5A fuse; supplied with spare F5A and F10A fuses and three 18 AWG wires | [amazon.fr](https://www.amazon.fr/dp/B0B567SDK6) |
| USB-C terminal-block adapter | 1 | | | |

## Controller board

- Plugged on the HUB75 input of module 1.
- Two USB-C ports: "USB" (flashing and serial, native USB CDC) and "Alim" (power only).
- BOOT button on GPIO0.
- Dedicated speaker port, driven by an on-board ES8311 audio codec (see Audio).
- One extension header: GND, 3V3, IO45, IO46. Both IOs are ESP32-S3 strapping pins: IO45 selects the VDD_SPI voltage, IO46 selects the boot mode together with IO0.
- HUB75 pin assignment: `src/display.cpp`.

## Display

- Mounting: portrait, side by side, 64×32 cm, all modules facing the same way.
- Chained OUT→IN with the ribbons.

## Power

- The power supply feeds the modules through the two Y cables (modules 1-2 and 3-4).
- The board is powered through its "Alim" USB-C port via the terminal-block adapter.
- The mains inlet switch is the only power button.

### Safety

Power-on order on the bench: mains first, then USB. Power-off: USB first, then mains. A board powered by USB with the panels off back-feeds the modules through the HUB75 lines.

## Buttons

Each button sits between its expander pin and GND (active low: bit at 0 = pressed), with a pull-up resistor from the pin to VCC (3V3).

| Expander pin | Button | Colour | Location |
|---|---|---|---|
| P0 | Foul left | Yellow | Front, 1st from the left |
| P1 | Point left | Green | Front, 2nd |
| P2 | Undo | White | Front, centre |
| P3 | Point right | Green | Front, 4th |
| P4 | Foul right | Yellow | Front, 5th |
| P5 | Brightness | Black | Rear panel |
| P6 | Reset | Red | Rear panel |
| P7 | Unused | | |
| INT | Not connected: the buttons are read by polling | | |

Left and right are as seen from the front.

## Audio

Pin numbers from Waveshare's `09_Music_Player` example ([github.com](https://github.com/waveshareteam/ESP32-S3-RGB-Matrix/tree/main/example/arduino_v3.3.7/09_Music_Player)).

| Signal | GPIO |
|---|---|
| Codec I2C SDA | IO47 |
| Codec I2C SCL | IO48 |
| I2S MCLK | IO12 |
| I2S BCLK | IO43 |
| I2S LRCK | IO38 |
| I2S data out (to the codec) | IO21 |
| Amplifier enable, active high | IO11 |

- The codec answers at I2C address 0x18, on a bus separate from the expander's.
- The codec stays silent until it is configured over I2C and the amplifier is enabled.

## I2C expander

| Board extension header | Expander input connector |
|---|---|
| GND | GND |
| 3V3 | VCC |
| IO45 | SDA |
| IO46 | SCL |

- Address 0x20 (A0–A2 jumpers at default); the jumpers allow 0x20 to 0x27.
- Bus speed: 100 kHz.
- Writing 0xFF to the expander turns all its pins into inputs.
- The firmware drives nothing on IO45 and IO46 before it starts the I2C bus (strapping pins, see Controller board).
- Fallback if the board does not boot with the expander wired: remove the module's pull-ups and enable the ESP32's internal ones after boot.
