#include "diagnostics.h"
#include "psram_check.h"

#include <esp_heap_caps.h>
#include <esp32-hal-psram.h>

namespace {
void printBytes(Print& output, const char* label, size_t bytes) {
    output.print(label);
    output.print(static_cast<unsigned long>(bytes));
    output.println(" bytes");
}
}

namespace diagnostics {
void printReport(Print& output) {
    output.println("\n=== Resona | ESP32-S3 diagnostics ===");
    output.print("Uptime (ms): ");
    output.println(millis());
    output.print("Chip model: ");
    output.println(ESP.getChipModel());
    output.print("Chip revision: ");
    output.println(ESP.getChipRevision());
    output.print("CPU cores: ");
    output.println(ESP.getChipCores());
    output.print("CPU frequency (MHz): ");
    output.println(ESP.getCpuFreqMHz());
    output.print("ESP-IDF SDK: ");
    output.println(ESP.getSdkVersion());
    printBytes(output, "Detected flash size: ", ESP.getFlashChipSize());
    output.print("Flash clock (Hz): ");
    output.println(ESP.getFlashChipSpeed());
    output.println("Build flash layout: provisional 4 MB, DIO, 80 MHz");
    printBytes(output, "Internal heap total: ", ESP.getHeapSize());
    printBytes(output, "Internal heap free: ", ESP.getFreeHeap());
    printBytes(output, "Internal heap minimum free since boot: ", ESP.getMinFreeHeap());
    printBytes(output, "Largest free internal 8-bit block: ",
               heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    output.print("PSRAM initialized: ");
    output.println(psramFound() ? "yes" : "no");
    printBytes(output, "PSRAM usable total: ", ESP.getPsramSize());
    printBytes(output, "PSRAM free: ", ESP.getFreePsram());
    if (!psramFound()) {
        output.println("PSRAM initialization failed; check the memory configuration and boot log.");
    }
    psram_check::printResult(output);
    output.println("=== Report complete; repeats every 5 seconds ===");
}
}
