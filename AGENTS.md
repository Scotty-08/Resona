# Resona development context

Resona is an AI-powered, gesture-controlled desktop audio visualizer. Its developer
is a junior in Computer Engineering at Iowa State University with TM4C123 and
electrical engineering coursework experience. Learning embedded systems, DSP,
and machine learning through hands-on implementation is a primary goal.

## Working rules

- Work directly in this repository; inspect existing files before editing.
- Work one milestone at a time. Do not scaffold a finished implementation.
- Initially use PlatformIO, C++, and the Arduino framework. Keep modules readable.
- Explain engineering decisions and distinguish measured results from estimates.
- Never fabricate builds, hardware tests, timing, memory, or accuracy results.
- Verify exact board/module variants and pin assignments before any wiring.
- Preserve existing work. Do not commit or push without explicit permission.
- Do not add AI authorship, contributor credit, or attribution to project content.
- Update documentation when verified hardware or milestone status changes.

## Environment and hardware

- Windows, VS Code, PlatformIO IDE, Git; repository C:\Projects\Resona.
- Remote: https://github.com/Scotty-08/Resona.git
- NVIDIA RTX 3050 available for future ML experiments.
- Three ESP32-S3 DevKitC-1 style boards with dual USB-C ports; exact flash and
  PSRAM variants unconfirmed. Do not assume official board connector placement.
- One module was reported as `ESO-32-S3-N16R8`, with USB-C ports labeled `USB`
  and `COM`. 16 MB flash and working nominal 8 MB PSRAM are confirmed on this
  board. Use COM for diagnostics; do not assume all three boards match.
- Three INMP441 I2S microphones and two VL53L0X sensors, headers unsoldered.
- DIANN 2.8-inch ILI9341 SPI 320x240 touchscreen; LCD and ESP32 headers installed.
- Breadboard, jumpers, resistors, capacitors, LEDs, buttons; university 3D printer.
- Nothing externally wired at project start; soldering equipment not yet available.
- Planned: Hosyond 3.2-inch IPS ILI9341V capacitive screen with FT6336U I2C touch;
  possible VL53L5CX multizone sensor.

## Milestone 1

Only establish structure, build tools, and serial board diagnostics. No external
wiring, display drivers, microphones, sensors, HID, or model implementation yet.
Use the USB-to-UART bridge for the initial serial path. The PlatformIO board ID
is a starting profile, not confirmation of hardware. Use a provisional 4 MB DIO
flash layout at 80 MHz. PSRAM was initially disabled, then enabled and tested
using `board_build.arduino.memory_type = dio_opi` and `BOARD_HAS_PSRAM`.
See docs/bring-up.md.

The baseline builds successfully on Espressif32 6.12.0 / Arduino-ESP32 2.0.17.
The stock framework lacks a 40 MHz DIO bootloader; the current build uses 80 MHz.

Bring-up update: CH343 on COM3 communicates and uploads verify, but the first
board bootloops in bootloader_reset. Direct esptool flash_id confirms rev v0.2,
16 MB flash (manufacturer 0x20/device 0x7018), and embedded 8 MB PSRAM.
The XMC startup check fails, matching upstream esp-idf issue #19396; esptool's
following success message is unconditional.

Current fix: tools/bootloader builds an experimental ESP-IDF 4.4.7 bootloader
from a project-local component copy, adding ONLY manufacturer 0x20/device
0x7018 to is_xmc_chip_strict. The vendor guard and prior ranges remain intact.
Shared framework sources were not changed. The generated bootloader was flashed
and verified; four diagnostic reports ran over a 17-second reset capture with
increasing uptime and no reset loop. One user-performed USB unplug/replug check
also passed: a 17-second capture without an intentional reset recorded reports
at 26,471, 31,523, and 36,575 ms. Initial cold-boot messages were not captured.
This is one cold-start observation, not long-term reliability validation.
Current PSRAM-enabled firmware builds and uploads successfully. A 22-second
reset capture shows initialization, four passing write/read patterns over 6 MiB,
then four increasing-uptime reports with no reset. Usable PSRAM: 8,386,279 bytes;
free after freeing test allocation: 8,386,035 bytes. Internal heap free: 373,100
bytes. Evidence: artifacts/bring-up/psram-test.txt. This tests a 6 MiB allocation,
not all addresses or long-term endurance. The earlier cold-start check used the
PSRAM-disabled firmware; cold-start testing with PSRAM enabled remains unperformed.

firmware uses tools/use_bootloader.py to require the locally generated binary.
On a fresh checkout first run `pio run -d tools/bootloader -t bootloader`.
Do not upload the helper's placeholder app. Original first-64-KiB backups and
serial captures are ignored under artifacts/bring-up; two original reads matched.
See tools/bootloader/README.md for experimental limitations and recovery context.

## Later objectives (not implemented)

I2S audio, FFT spectrum bars, waveform, bass and peak-frequency detection;
clock/media views and touch UI; USB HID media controls; custom gesture ML and
TensorFlow Lite Micro inference on ESP32-S3; FreeRTOS tasks; printed enclosure;
optional desktop companion.

Use Python with TensorFlow/Keras as the planned training path to TFLite
conversion, integer quantization, and TensorFlow Lite Micro. Select compatible
versions and supported operators when that milestone begins. Collect original
sensor datasets, preprocess and engineer features, split by recording session
to avoid leakage, validate with confusion matrices, and measure embedded results.
Gesture targets: left/right swipe, raise/lower hand, hover, double wave, and
no gesture/background movement. Validate sensor observability before promising
all classes: a single scalar distance sensor cannot directly measure direction.

## Milestone 2: display (verified 2026-12-28)

ILI9341 wired per hardware/README.md, driven by LovyanGFX 1.3.2 in
firmware/src/display.cpp (landscape test pattern and moving marker, timed with
millis(); no FreeRTOS tasks yet). Pixel read-back matched and the user confirmed
colors on screen. Pass 16-bit colors as uint16_t or int: LovyanGFX treats
uint32_t as 24-bit RGB888, which caused wrong bar colors in the first test.
Milestone 1's cold start with PSRAM enabled passed once, with the display wired.
This supersedes the Milestone 1 restrictions and outstanding cold-start note above.
Microphone and distance sensor headers are still unsoldered.

## Spectrum animation (branch feature/spectrum-animation)

firmware/src/spectrum_source.cpp produces SIMULATED band levels;
spectrum_view.cpp smooths and draws them through a 320x200 16-bit sprite in
internal RAM. This replaces the static display test pattern. Verified on screen
by the user. At 20 MHz SPI: 18.5-18.7 frames/s, draw about 0.5 ms, push
51.2 ms; internal heap free about 237 KB. No audio input yet.
At 40 MHz (current): 29.7-30.0 frames/s (code limit 30), push 25.6 ms, and the
user saw no glitches in a short observation.

## View modes (branch feature/view-modes)

The BOOT button (GPIO0, debounced in button.cpp) switches between spectrum and
waveform views. view_manager.cpp owns the sprite and calls the active view. Both
data sources are still SIMULATED. User verified switching on the board.
Spectrum measured 29.7 frames/s; waveform frame rate was not measured.

## Connection decision

The user wants wireless media control (for example skipping Spotify tracks by
gesture). Plan Bluetooth LE HID instead of the originally listed USB HID. USB
still supplies power and programming. ESP32-S3 has no Bluetooth Classic, so it
cannot receive Bluetooth audio; visualization uses the microphone. Not built.

## Microphone (verified 2026-12-30)

microphone.cpp captures the INMP441 at 32 kHz with the ESP-IDF 4.4 I2S driver
(wiring in hardware/README.md). The waveform view shows live audio and the user
confirmed it reacts to whistles and claps. Quiet-room readings were rms about
20k-25k of 24-bit full scale in the quietest captures. Spectrum is still simulated.

## FFT spectrum (verified 2026-12-30)

spectrum_source.cpp applies a Hann window and a 1024-point radix-2 FFT (fft.cpp)
to 32 kHz mic samples, giving 20 log-spaced bars (60 Hz-15 kHz), peak frequency
and bass-hit detection. The spectrum is now live and is the startup view.
Self-test with a generated 1000 Hz tone reads 1000.0 Hz. The user confirmed
100 Hz and 1000 Hz test tones light the expected bars; BASS detection has not
been explicitly confirmed. About 30 frames/s. Per-bar floors are constants
measured in one room; a noise calibration feature is a future improvement.
This supersedes earlier notes that the spectrum is simulated.
