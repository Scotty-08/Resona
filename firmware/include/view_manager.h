#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// Owns the frame buffer and chooses which view draws into it.
namespace view_manager {
bool begin(lgfx::LGFX_Device& screen);
void next(Print& output);
void update(uint32_t timeMs);
// Print frame rate and timing measured since the previous call.
void printStats(Print& output);
}
