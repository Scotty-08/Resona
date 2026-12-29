#include "button.h"

namespace {
constexpr int kPin = 0;
constexpr uint32_t kDebounceMs = 30;
bool lastReading = HIGH;
bool stableState = HIGH;
uint32_t changedMs = 0;
}

namespace button {
void begin() {
    pinMode(kPin, INPUT_PULLUP);
}

// Contacts bounce for a few milliseconds, so accept a new state only after the
// reading has stayed the same for kDebounceMs.
bool wasPressed(uint32_t nowMs) {
    const bool reading = digitalRead(kPin);
    if (reading != lastReading) {
        lastReading = reading;
        changedMs = nowMs;
    }
    if (nowMs - changedMs < kDebounceMs || reading == stableState) return false;
    stableState = reading;
    return stableState == LOW;  // Report the press, not the release.
}
}
