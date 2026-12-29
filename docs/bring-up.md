# Milestone 1: board bring-up

## Current status

PSRAM is now enabled using the installed Arduino `dio_opi` SDK configuration
(DIO flash, octal PSRAM at 80 MHz) and `BOARD_HAS_PSRAM`. The new build and
upload passed. A 22-second reset capture recorded all four startup-test passes
and diagnostic reports at 3,710, 8,762, 13,814, and 18,866 ms without restarting.
Current memory readings:

- Detected flash: 16,777,216 bytes; configured layout remains 4 MB.
- Internal heap: 397,756 bytes total, 373,100 free, 367,952 minimum free.
- Largest internal 8-bit free block: 335,860 bytes.
- Usable PSRAM heap: 8,386,279 bytes total, 8,386,035 free after the test.

Heap capacity is slightly below the nominal 8 MiB chip size due to reserved
space and allocator overhead. The test allocates 6 MiB specifically from PSRAM,
writes a whole-region pattern, then reads every word back. Patterns are
alternating bits, their inverse, a word-index pattern, and its inverse. This
helps detect bit and address aliasing faults while exceeding the CPU cache size.
The allocation is freed after testing, and the result repeats in every report.
It is a basic partial-capacity check, not full coverage or endurance testing.
Evidence: `artifacts/bring-up/psram-test.txt`. The earlier cold-start observation
below was with PSRAM disabled; a cold-start check of this version is outstanding.

### Earlier baseline observations (PSRAM disabled)

The first board now runs the Arduino diagnostics on COM3 after a source-built,
experimental bootloader compatibility change for XMC flash ID 0x207018.
The upload was verified. A reset capture recorded four reports at 1,211, 6,263,
11,315, and 16,367 ms without another boot. Observed flash: 16,777,216 bytes;
internal heap total: 400,748 bytes; free: 375,884 bytes; minimum free: 370,736
bytes; largest free internal 8-bit block: 335,860 bytes. PSRAM remains disabled.
These are observations from one short run, not performance guarantees.

One user-performed USB unplug/replug test passed. A 17-second UART capture
without an intentional reset recorded reports at 26,471, 31,523, and 36,575 ms;
flash and heap values matched the initial capture. No reset appeared during
this capture. The initial cold-boot messages were missed because capture began
after reconnection. Evidence: `artifacts/bring-up/cold-start.txt` (local, ignored).
This establishes one successful cold-start observation, not long-term stability.
The earlier failure history below is
retained for diagnosis. See [the bootloader guide](../tools/bootloader/README.md).
On a fresh checkout build the helper bootloader before building firmware.

## Verified development environment

PlatformIO Core 6.2.0 is installed in the user's `.platformio/penv/Scripts`
directory with Python 3.11.7. VS Code's PlatformIO IDE extension is installed.
Git is available and origin points to `Scotty-08/Resona`. At initial inspection
the repository had no commits and no project files. `pio` was not on the ordinary
PowerShell PATH; use the full executable path or PlatformIO's terminal.

## Build verification

`pio run -d firmware` completed successfully with Espressif32 6.12.0 and
Arduino-ESP32 2.0.17 (framework package 3.20017.241212+sha.dcc1105b).
Current application flash use: 270,609 / 1,310,720 bytes; static RAM use:
18,620 / 327,680 bytes. These limits describe the selected build configuration,
not detected physical capacities or runtime free heap.

The initial 40 MHz DIO configuration failed because this framework ships only
an 80 MHz DIO bootloader for ESP32-S3. Switching to 80 MHz resolved the build
failure. The generated image uses the requested 4 MB flash layout. PlatformIO's
N8 / 8 MB banner is inherited board-profile metadata, not device detection.
Upload and runtime checks passed as described above. Generated `.pio/` artifacts are ignored.

### First hardware observation

Windows identified the COM connector's bridge as USB-Enhanced-SERIAL CH343
on COM3. The first supplied serial capture repeatedly reports
`rst:0x3 (RTC_SW_SYS_RST)` and `Saved PC:0x403cd9aa`, without the diagnostic
banner. That address resolves to `bootloader_reset` in the installed DIO
bootloader ELF. This establishes a boot-stage reset, not its underlying cause.
The local partition binary parses successfully and the application image passes
esptool's image validation. At that stage, runtime bring-up had not succeeded.

Follow-up upload output confirms verification of all four flashed regions.
A direct `flash_id` query detects 16 MB XMC flash, manufacturer 0x20/device
0x7018, and an ESP32-S3 rev v0.2 with embedded 8 MB PSRAM. The XMC startup
check fails; esptool 4.9.0 prints its subsequent success message unconditionally.
This closely matches https://github.com/espressif/esp-idf/issues/19396 .
The same board was subsequently brought up with the source-built compatibility
bootloader; no second board was needed.

## Connect and identify

The user reports an N16R8 module and USB-C connectors labeled `USB` and `COM`.
Use **COM** for this build. Detected memory is 16 MB flash / nominal 8 MB PSRAM.
The current build uses a provisional 4 MB flash layout with octal PSRAM enabled.

1. Leave every sensor and display disconnected. Place one ESP32 board on a
   nonconductive surface and use one known data-capable USB cable.
2. Read the metal module's full marking, including its memory suffix, and the
   labels next to both USB connectors. Record these before changing memory settings.
3. Run `pio device list` or open Windows Device Manager > Ports (COM & LPT)
   before connecting. Connect the port marked UART, USB-UART, or COM if present.
   Run the list again and note the newly appearing COM port.
4. A CP210x or CH340/CH343 description generally identifies a USB-to-UART bridge.
   An Espressif USB JTAG/serial device generally identifies the native USB path.
   These boards are third-party dual USB-C variants, so do not infer left/right
   port placement from an official board photo. If labels are unclear, identify
   the device exposed by each connector, testing one cable/connector at a time.
5. If no port appears, try a verified data cable and another PC USB port. Check
   Device Manager for an unknown device and identify its hardware ID before
   obtaining a driver from the bridge manufacturer's official site.

This firmware uses UART serial output. The native USB connector may allow flashing
but does not provide this build's application serial output. USB HID comes later.

## Build, upload, monitor

Run these in PowerShell from `C:\Projects\Resona`; replace `COMx` with the actual
bridge port. Close any serial monitor before uploading.

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio run -d tools/bootloader -t bootloader
& $pio run -d firmware
& $pio device list
& $pio run -d firmware -t upload --upload-port COMx
& $pio device monitor -p COMx -b 115200
```

Exit the monitor with Ctrl+C. In VS Code, opening `firmware/` makes PlatformIO's
Build, Upload, and Serial Monitor actions available for this project.

If uploading stalls at Connecting, hold BOOT, press and release RESET/EN, then
release BOOT and retry the upload. After a manual download-mode upload, press
RESET/EN once if the application does not start. If the tool reports a different
chip family, stop and identify the board instead of overriding the check.

## Validate actual output

- Confirm `Resona | ESP32-S3 diagnostics` and a chip model identifying ESP32-S3.
- Confirm reports repeat about every five seconds and uptime increases.
- Save the actual detected flash bytes and module marking. The provisional
  configured 4 MB layout is not a physical capacity measurement.
- Record total/free/minimum heap and largest free internal allocation. Free
  heap is dynamic; it is not all physical SRAM, and fragmentation affects the
  largest available allocation.
- Expect `PSRAM initialized: yes`, about 8 MiB of usable heap, and
  `PSRAM startup test: PASS - 6 MiB, 4 patterns; allocation freed`.
  A failed allocation or mismatch is explicitly reported, not treated as PASS.
- Confirm no repeated resets or boot errors. Preserve error text if boot fails.

The measured results above apply only to this board and these short captures.
The baseline assumes conventional SPI flash; unusual octal-flash modules need
their own verified configuration before upload.

## Engineering choices and references

Diagnostics are separate from Arduino entry points so later modules can be
added without expanding one large main file. Periodic reports make late serial
monitor connections usable. No GPIO, LEDs, buses, networking, or user tasks are
configured in this milestone; Arduino already runs on the ESP32 FreeRTOS runtime.

- [PlatformIO board profile](https://docs.platformio.org/en/latest/boards/espressif32/esp32-s3-devkitc-1.html)
  defaults to an N8 board; it does not identify the attached hardware.
- [Espressif DevKitC-1 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
  documents the two USB paths and BOOT/RESET sequence. Third-party connector
  placement and bridge hardware must be checked on the actual board.

## Cold start with PSRAM (2026-12-28)

After a user unplug/replug with the display wired, a capture without a reset
pulse showed reports at 13,814 and 18,866 ms with the PSRAM test passing.
One observation only. This closes the outstanding check noted above.
