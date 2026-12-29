# Debugging log

Problems hit during bring-up, how they were narrowed down, and what fixed them.

## 1. Build failed at 40 MHz flash clock

- **Symptom:** the first firmware build failed with a 40 MHz DIO flash setting.
- **Cause:** this Arduino framework ships only an 80 MHz DIO bootloader for ESP32-S3.
- **Fix:** build with `board_build.f_flash = 80000000L`.

## 2. Boot loop after a successful upload

- **Symptom:** repeated `rst:0x3 (RTC_SW_SYS_RST)` and `Saved PC:0x403cd9aa`,
  with no application output. (This first capture was not saved to a file.)
- **Ruled out:** upload hashes verified, and the partition table and
  application image passed validation.
- **Narrowing down:** the saved PC resolved to `bootloader_reset` in the
  bootloader ELF, so the failure was before the application. `esptool flash_id`
  reported an XMC flash, manufacturer 0x20, device 0x7018, and a failed XMC
  startup check. esptool 4.9.0 prints a success message even after that failure.
- **Cause:** ESP-IDF 4.4.7 does not accept this flash ID. Matches
  [esp-idf issue 19396](https://github.com/espressif/esp-idf/issues/19396).
- **Fix:** a source-built bootloader that adds only this ID, see
  [tools/bootloader](../tools/bootloader/README.md). It is experimental.
- **Evidence:** [boot after the fix](logs/boot-after-xmc-fix.txt).

## 3. PSRAM not available

- **Symptom:** diagnostics reported 0 bytes of PSRAM on an N16R8 module.
- **Cause:** the baseline build did not enable it.
- **Fix:** `memory_type = dio_opi` and `BOARD_HAS_PSRAM`, followed by a 6 MiB
  write/read test.
- **Evidence:** [PSRAM test](logs/psram-test.txt).

## 4. Wrong colors on the display test

- **Symptom:** the RED bar was green, GREEN was blue, and WHITE was cyan, while
  white text and the yellow marker looked correct. Pixel read-back passed.
- **Clue:** only colors held in an array were wrong, so wiring and panel
  settings were unlikely causes.
- **Cause:** the array was `uint32_t`. LovyanGFX reads that as 24-bit RGB888,
  but `TFT_RED` and similar are 16-bit RGB565 values.
- **Fix:** store them as `uint16_t`. Confirmed on the screen.
- **Lesson:** the read-back used `color888()` and could not catch this bug.

## Cold start check

After an unplug/replug with PSRAM enabled and the display wired, the board
booted and passed its tests. One observation, not a reliability test.
[Capture](logs/cold-start-with-display.txt).
