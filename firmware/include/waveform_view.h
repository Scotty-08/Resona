#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace waveform_view {
// Draw the newest microphone samples.
void draw(lgfx::LGFX_Sprite& frame);
}
