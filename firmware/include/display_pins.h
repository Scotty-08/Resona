#pragma once

// Wiring plan for the 2.8-inch ILI9341 module. See ../../hardware/README.md.
// VCC and LED are tied to 3V3, so there is no software backlight control.
namespace display_pins {
constexpr int kCs = 10;
constexpr int kMosi = 11;
constexpr int kSclk = 12;
constexpr int kMiso = 13;
constexpr int kDc = 9;
constexpr int kReset = 14;
}
