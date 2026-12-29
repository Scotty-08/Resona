#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace spectrum_view {
// Draw the spectrum into a cleared frame. seconds is the time since last frame.
void draw(lgfx::LGFX_Sprite& frame, uint32_t timeMs, float seconds);
}
