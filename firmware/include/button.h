#pragma once

#include <Arduino.h>

namespace button {
// The board's BOOT button: GPIO0 to ground when pressed.
void begin();
// True once for each debounced press. Call often.
bool wasPressed(uint32_t nowMs);
}
