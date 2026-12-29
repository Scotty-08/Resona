"""Require the locally built compatibility bootloader; never silently fall back."""
from pathlib import Path

Import("env")

root = Path(env.subst("$PROJECT_DIR")).parent
bootloader = root / "tools/bootloader/.pio/build/xmc_bootloader/bootloader.bin"
if not bootloader.is_file():
    raise RuntimeError(
        "Build the XMC bootloader first: pio run -d tools/bootloader -t bootloader"
    )
if not 0 < bootloader.stat().st_size <= 0x8000:
    raise RuntimeError("Bootloader size must fit below the partition table at 0x8000")
env.BoardConfig().update("build.arduino.custom_bootloader", str(bootloader))
print("Using project-local experimental bootloader for flash ID 0x207018")
