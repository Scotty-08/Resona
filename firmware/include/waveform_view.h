#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace waveform_view {
void draw(lgfx::LGFX_Sprite& frame, uint32_t timeMs);
}
