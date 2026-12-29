# Hardware and wiring

The reference build uses an ESP32-S3-Zero, SPI ILI9488 LCD, click encoder and 4 × 4 WS2812 matrix. The [English A3 diagram](../hardware/wiring/wiring-a3.pdf) is the authoritative connection overview for this revision.

![Wiring diagram](../hardware/wiring/wiring.png)

## Bill of materials

| Qty | Component | Notes |
| ---: | --- | --- |
| 1 | ESP32-S3-Zero | Native USB-C and 3.3 V GPIO |
| 1 | 3.5-inch ILI9488 SPI TFT | 480 × 320, module compatible with 3.3 V logic |
| 1 | EC11 rotary encoder with switch | Round 23 mm PCB, approximately 6 mm split shaft |
| 1 | WS2812-compatible RGB board | 4 × 4, 16 LEDs, 30 × 30 mm |
| 1 | SN74AHCT125N | DIP-14, 5 V powered buffer |
| 1 | 10 kΩ resistor | Data-input pull-down |
| 1 | 330 Ω resistor | Series resistor close to RGB DIN |
| 1 | 100 nF capacitor | Supply bypass close to buffer pins 14 and 7 |
| 1 | 1000 µF / 10 V capacitor | Optional RGB supply bulk capacitance, observe polarity |
| 1 | 60 × 40 mm perfboard | Wiring and controller mount |
| — | Hook-up wire, headers and USB-C data cable | Verify connector fit and strain relief |
| 7 | R1 printed parts | See enclosure instructions |

## ESP32 pin mapping

| ESP32-S3 | LCD / encoder / RGB |
| --- | --- |
| GPIO12 | TFT SCK / CLK |
| GPIO11 | TFT SDI / MOSI |
| GPIO10 | TFT CS |
| GPIO9 | TFT DC / RS |
| GPIO8 | TFT RESET |
| GPIO6 | EC11 A / S1 |
| GPIO7 | EC11 B / S2 |
| GPIO4 | EC11 KEY / SW |
| GPIO5 | RGB data via AHCT125 pin 2 (1A) |
| 3V3 | Compatible TFT and encoder VCC |
| GND | Common ground |
| USB GPIO19, GPIO20 | Reserved for native USB |

TFT SDO/MISO, SD slot and touch pins are unused. Check the actual silkscreen rather than assuming physical header order. An opposite encoder channel arrangement reverses rotation; exchanging A and B or adapting the direction mapping resolves that.

## RGB level shifter

| SN74AHCT125N pin | Connection |
| --- | --- |
| 1 (/1OE) | GND |
| 2 (1A) | GPIO5 + 10 kΩ to GND |
| 3 (1Y) | Through 330 Ω to RGB DIN |
| 4, 10, 13 (unused /OE) | +5 V |
| 5, 9, 12 (unused A) | GND |
| 6, 8, 11 (unused Y) | Unconnected |
| 7 | GND |
| 14 | +5 V |

RGB VCC uses 5 V and shares ground with the ESP32. RGB DOUT is unused. Do not feed 5 V into ESP32 GPIO. The firmware caps LED color channels to 12/255, but confirm supply capacity and actual current, including startup and faults. Do not connect two independent 5 V sources together. If using a separate regulated RGB supply, share ground and isolate its 5 V rail from the USB rail.

The TFT backlight pin is module-dependent. Only connect it to a suitable supply after confirming current limiting and regulator capacity. Never drive the backlight directly from a GPIO. Confirm polarity and rated voltage of every module before powering the build.

## First power-up

Disconnect USB before changing any wiring. Inspect for solder bridges and shorts. Test the ESP32 USB connection by itself first, then the display and encoder, then the buffered RGB chain. Verify the 3.3 V and 5 V rails and check for unstable enumeration or unexpected heating before closing the case.

The enclosure is based on the original project's measured modules. Different boards, connector housings and cable routing may require CAD changes.
