# Hardware status

The display wiring below is the only verified external connection. Milestone 1
used only an ESP32-S3 board and its USB-to-UART connector. Record full module markings, flash
and PSRAM variants, USB bridge identity, and board revision during bring-up.

User-reported module marking: `ESO-32-S3-N16R8` (transcribed as provided).
The N16R8 suffix indicates nominal 16 MB flash and 8 MB PSRAM. Flash capacity
is now confirmed below; the exact module manufacturer is unverified. Both connectors are USB-C,
labeled `USB` and `COM`. Use `COM` for this UART diagnostic build.
The build retains its provisional 4 MB flash layout. Octal PSRAM is now enabled
and a startup test checks four patterns across a 6 MiB allocation before freeing it.

Before later wiring, verify the actual board pinout and peripheral power levels,
including flash/PSRAM-reserved GPIOs and boot strapping pins. Do not use loose
unsoldered microphone or sensor headers for electrical connections.

## First board: direct identification

The CH343 bridge is on COM3. An esptool 4.9.0 `flash_id` query reports ESP32-S3
revision v0.2, embedded 8 MB PSRAM (AP_3v3), 16 MB flash, manufacturer 0x20,
device 0x7018, quad flash wiring, and 3.3 V flash supply configuration.
PSRAM now initializes: 8,386,279 usable bytes and 8,386,035 bytes free after
the four-pattern 6 MiB test passed. A 22-second reset capture showed no restart.

Uploading verifies successfully, but the baseline bootloops. XMC startup checks
fail in esptool; its following success message is unconditional in this version.
An upstream report matches this flash ID and boot failure:
https://github.com/espressif/esp-idf/issues/19396
That report describes an experimental workaround, not a validated fix. No
flash erase-all or eFuse changes have been applied.

Follow-up: a source-built bootloader with an exact-ID compatibility exception
was flashed and verified. The diagnostic application then ran for a 17-second
capture with four increasing-uptime reports and detected 16,777,216 flash bytes.
After one user-performed USB unplug/replug, three more reports were captured
with increasing uptime and no resets during the 17-second observation. This is
experimental support; long-term reliability and cold starts with the newly
enabled PSRAM are untested. See ../tools/bootloader/README.md for the build.

## Display wiring (verified 2026-12-28)

Module: 2.8-inch 240x320 SPI TFT, board marking V1.1, 14-pin header. Pin labels
and ESP32 header labels were read from photos of the actual parts.

| Display pin | ESP32-S3 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO10 |
| RESET | GPIO14 |
| DC | GPIO9 |
| SDI (MOSI) | GPIO11 |
| SCK | GPIO12 |
| LED | 3V3 |
| SDO (MISO) | GPIO13 |

Touch (`T_*`) and SD card pins stay unconnected. GPIO10-13 are the Arduino
default SPI pins on ESP32-S3. VCC uses 3V3 because the state of jumper J1
(regulator bypass) is unconfirmed, and 3.3 V is safe in either state.

Verified: pixel read-back returned 252,0,0 for a red write, and the user
confirmed bar colors on the physical screen after a software color-type fix.
SPI write clock is 40 MHz (raised from 20 MHz), read clock 10 MHz. No glitches
were seen on screen in a short observation. Higher speeds are untested.

## Microphone wiring (verified 2026-12-30)

INMP441 module with soldered headers. Display VCC, display LED and mic VDD now
share the breadboard + rail, fed by one ESP32 3V3 pin.

| Mic pin | ESP32-S3 pin |
|---|---|
| VDD | 3V3 (via rail) |
| GND | GND |
| L/R | GND |
| SCK | GPIO4 |
| WS | GPIO5 |
| SD | GPIO6 |

Two VL53L0X sensors are soldered but not wired.
