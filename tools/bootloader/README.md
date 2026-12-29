# XMC 0x207018 bootloader compatibility build

This board uploads successfully but the stock Arduino bootloader resets during
the XMC startup check. ESP-IDF 4.4.7's accepted-ID function omits manufacturer
0x20/device 0x7018, which the attached board reports. This helper builds from
source with a narrowly scoped exception for that ID. The firmware application
remains Arduino/C++.

This is experimental support, not an official manufacturer fix. Accepting the
initial ID skips the special XMC recovery sequence for this exact part. Normal
boot and serial diagnostics have been observed; full flash integrity/endurance
and reliable operation across power conditions are not established.

## Rebuild

From the repository root, using PlatformIO's terminal or its full executable path:

```powershell
pio run -d tools/bootloader -t bootloader
pio run -d firmware
pio run -d firmware -t upload --upload-port COM3
```

The helper selects the Arduino-compatible ESP-IDF 4.4.7 package. Its pre-build
script checks the original source hash, copies `bootloader_support` into the
ignored local `bootloader_components/` directory, and adds the ID condition
after the vendor guard. Shared PlatformIO framework files remain unchanged.
The firmware pre-build script requires this generated bootloader and sets
Arduino's custom bootloader path, preventing silent fallback on a fresh checkout.
Rebuild the helper after changing its patch or configuration.

Only build the helper's **bootloader** target. Do not upload the helper project:
its placeholder application is not Resona. Keep bootloader and firmware flash
mode, frequency, and partition-table offset consistent.

## Validation and recovery

The compiled `is_xmc_chip_strict` function was disassembled to confirm the new
0x70/0x18 checks and the retained 0x20 vendor guard. The image is 21,216 bytes,
below the partition table at 0x8000. Esptool verified the flashed image.

One user-performed USB unplug/replug check subsequently passed. A 17-second
capture without a reset pulse recorded three reports with uptime increasing
from 26,471 to 36,575 ms and no restart. Capture started after boot, so the
initial boot messages were not recorded. See `artifacts/bring-up/cold-start.txt`.

Two reads of the original first 64 KiB matched SHA-256:
`a51fa4d47a061141ae7341f620fa2c174c4bfdec9cc78da751349ddf05741ab7`.
Local backups are in `artifacts/bring-up/original-first64k-a.bin` and `-b.bin`.
They include the original bootloader, partition table, NVS, and OTA metadata.
Restoring all 64 KiB also restores those data regions, so preserve them before
any future recovery. The original Arduino bootloader remains available in the
installed framework; restoring it restores the original boot-loop behavior on
this board. ROM BOOT/RESET download mode remains the recovery path.

The uploader's XMC warning still appears because esptool has its own detection
logic. Its version 4.9.0 prints a success message unconditionally after a failed
check. Upload verification and subsequent application output are the evidence
to use, not that success message.

References:
- https://github.com/espressif/esp-idf/issues/19396
- https://github.com/espressif/esptool/issues/1189
