#include "psram_check.h"

#include <esp32-hal-psram.h>
#include <esp_heap_caps.h>

namespace {
constexpr size_t kTestBytes = 6U * 1024U * 1024U;
constexpr size_t kWordCount = kTestBytes / sizeof(uint32_t);
constexpr unsigned kPassCount = 4;
enum class Status { NotRun, NoPsram, AllocationFailed, Mismatch, Passed };
Status status = Status::NotRun;
unsigned completedPasses = 0;
size_t failedIndex = 0;
uint32_t expectedValue = 0;
uint32_t actualValue = 0;

uint32_t pattern(unsigned pass, size_t index) {
    if (pass == 0) return 0xAAAAAAAAU;
    if (pass == 1) return 0x55555555U;
    // Unique word-index pattern and its complement help expose address aliasing.
    const uint32_t addressPattern = static_cast<uint32_t>(index) ^ 0xA5C39E71U;
    return pass == 2 ? addressPattern : ~addressPattern;
}
}

namespace psram_check {
void run(Print& output) {
    completedPasses = 0;
    if (!psramFound()) {
        status = Status::NoPsram;
        return;
    }
    auto* memory = static_cast<uint32_t*>(
        heap_caps_malloc(kTestBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (memory == nullptr) {
        status = Status::AllocationFailed;
        return;
    }
    output.println("PSRAM check: testing 6 MiB, four write/read passes...");
    volatile uint32_t* words = memory;
    for (unsigned pass = 0; pass < kPassCount; ++pass) {
        // Write the entire region before reading; 6 MiB exceeds the data cache.
        for (size_t i = 0; i < kWordCount; ++i) {
            words[i] = pattern(pass, i);
            if ((i & 0x3FFFU) == 0) delay(1);
        }
        for (size_t i = 0; i < kWordCount; ++i) {
            const uint32_t expected = pattern(pass, i);
            const uint32_t actual = words[i];
            if (actual != expected) {
                failedIndex = i;
                expectedValue = expected;
                actualValue = actual;
                status = Status::Mismatch;
                heap_caps_free(memory);
                return;
            }
            if ((i & 0x3FFFU) == 0) delay(1);
        }
        ++completedPasses;
        output.print("PSRAM pass ");
        output.print(completedPasses);
        output.println("/4: PASS");
    }
    heap_caps_free(memory);
    status = Status::Passed;
}

void printResult(Print& output) {
    output.print("PSRAM startup test: ");
    switch (status) {
        case Status::NotRun: output.println("NOT RUN"); break;
        case Status::NoPsram: output.println("FAIL - PSRAM not initialized"); break;
        case Status::AllocationFailed: output.println("FAIL - cannot allocate 6 MiB in PSRAM"); break;
        case Status::Passed: output.println("PASS - 6 MiB, 4 patterns; allocation freed"); break;
        case Status::Mismatch:
            output.print("FAIL - pass ");
            output.print(completedPasses + 1);
            output.print(", byte offset ");
            output.print(static_cast<unsigned long>(failedIndex * sizeof(uint32_t)));
            output.print(", expected 0x");
            output.print(expectedValue, HEX);
            output.print(", read 0x");
            output.println(actualValue, HEX);
            break;
    }
}
}
