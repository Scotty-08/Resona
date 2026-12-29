"""Build a project-local ESP-IDF component with one experimental flash-ID addition."""
from pathlib import Path
import hashlib
import shutil

Import("env")

framework = Path(env.PioPlatform().get_package_dir("framework-espidf"))
source = framework / "components" / "bootloader_support"
destination = Path(env.subst("$PROJECT_DIR")) / "bootloader_components" / "bootloader_support"
relative = Path("src/bootloader_flash.c")
expected = "719374abebb0831d9e08dc784a5d36504fdadbcbf3b1d509e29057d2a1b3c2df"
if hashlib.sha256((source / relative).read_bytes()).hexdigest() != expected:
    raise RuntimeError("Unexpected ESP-IDF bootloader_flash.c; review before applying patch")
original = (source / relative).read_text(encoding="utf-8")
function_start = original.index("static IRAM_ATTR bool is_xmc_chip_strict(uint32_t rdid)")
insertion = original.index("    bool matched = false;", function_start)
addition = (
    "    // Resona experimental support for the observed 16 MB flash ID only.\n"
    "    // This accepts the normal RDID and skips the XMC recovery sequence.\n"
    "    if (mfid == 0x70 && cpid == 0x18) {\n"
    "        return true;\n"
    "    }\n\n"
)
patched = original[:insertion] + addition + original[insertion:]
if "vendor_id != XMC_VENDOR_ID" not in original[function_start:insertion]:
    raise RuntimeError("Unexpected ESP-IDF source: vendor guard missing")

# Never modify PlatformIO's shared framework installation.
def copy_if_changed(src, dst):
    src, dst = Path(src), Path(dst)
    if not dst.exists() or src.read_bytes() != dst.read_bytes():
        shutil.copy2(src, dst)
    return str(dst)

if not destination.exists():
    shutil.copytree(source, destination, copy_function=copy_if_changed)
target = destination / relative
if target.read_text(encoding="utf-8") != patched:
    target.write_text(patched, encoding="utf-8")
print("Bootloader: project-local XMC 0x207018 compatibility exception enabled")
