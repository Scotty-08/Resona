# Resona

An AI-powered, gesture-controlled desktop audio visualizer built to explore
embedded systems, digital signal processing, and machine learning.

## Current milestone

Live audio visualization works: an INMP441 microphone feeds an FFT spectrum
(20 bars, peak frequency, bass detection) and a waveform view at about 30
frames/s, switched with the BOOT button. See [wiring](hardware/README.md).
Touch, gestures, machine learning and media control are not implemented.

The notes below are from milestone 1: board bring-up with PlatformIO, C++, and Arduino on ESP32-S3. The diagnostic
firmware reports chip identity, detected flash capacity, internal heap statistics,
and initialized PSRAM information at 115200 baud every five seconds. No external
wiring is needed. Upload and UART diagnostics now work on the first board after
an experimental, source-built bootloader fix for its XMC flash ID. A 17-second
capture recorded four reports with increasing uptime and no repeated resets.
One user-performed unplug/replug test also passed: three reports were captured
after reconnection with increasing uptime and no resets during the capture.

Host build passed with Espressif32 6.12.0 / Arduino-ESP32 2.0.17. The linker
reported 270,609 bytes of application flash and 18,620 bytes of static RAM use;
these are build results, not runtime free-memory measurements.

Current runtime: 16,777,216 bytes detected flash, 397,756 bytes total internal
heap, and 373,100 bytes free internal heap. Octal PSRAM initializes successfully:
8,386,279 usable bytes, 8,386,035 free after the startup test. Four write/read
patterns passed across a 6 MiB PSRAM allocation, which is then freed. The test
result repeats in each report. This is a basic check, not a full memory stress test.
See [bootloader build and limitations](tools/bootloader/README.md).

The N16R8 marking agrees with detected 16 MB flash and esptool's 8 MB embedded
PSRAM identification. Use the USB-C connector labeled **COM**. The initial build uses a provisional
4 MB flash layout, DIO at 80 MHz, UART output, and octal PSRAM (`dio_opi`).
Reported flash capacity and configured flash layout are different concepts;
the flash layout still uses only the first 4 MB of the detected 16 MB device.

Problems solved so far are written up in the [debugging log](docs/debugging-log.md).

## Layout

```text
firmware/                 PlatformIO project
  src/                   C++ implementation
  include/               Project headers
  lib/                   Future project-local libraries
  test/                  Future firmware tests
machine-learning/
  datasets/              Future recordings and dataset documentation
  models/                Future trained/exported models
  training/              Future Python training pipeline
  inference/             Future conversion and inference checks
desktop/                 Optional companion application
hardware/                Verified hardware inventory and wiring
docs/                    Bring-up and engineering notes
```

## Build and first upload

Open `firmware/` in VS Code with PlatformIO IDE, then select **Build**.
Alternatively, from the repository root in PowerShell:

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio run -d tools/bootloader -t bootloader # Required once on a fresh checkout
& $pio run -d firmware
& $pio device list
# Replace COMx with the USB-to-UART port identified by unplug/replug.
& $pio run -d firmware -t upload --upload-port COMx
& $pio device monitor -p COMx -b 115200
```

See [the bring-up guide](docs/bring-up.md) for port identification, BOOT/RESET
recovery, output checks, and memory configuration caveats. Build dependencies
are pinned to PlatformIO Espressif32 6.12.0; PlatformIO downloads LovyanGFX 1.3.2 automatically.

## Planned milestones

1. Serial diagnostics and confirmed board identity.
2. Verified display wiring and basic rendering.
3. I2S capture and waveform, then FFT spectrum, bass and peak detection.
4. Touch UI, clock/media views, and measured FreeRTOS scheduling.
5. Distance sensing and gesture dataset collection.
6. Python TensorFlow/Keras training, validation, confusion matrices, quantization,
   and TensorFlow Lite Micro deployment.
7. USB HID media controls, integration, and printed enclosure.

An optional desktop companion can follow. Future gesture targets include swipes,
raise/lower, hover, double wave, and background movement; feasibility depends on
sensor placement and recorded evidence. Audio capture and FFT from milestone 3 are done; later items are not implemented.
