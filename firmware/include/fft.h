#pragma once

#include <Arduino.h>

namespace fft {
constexpr size_t kSize = 1024;  // Must be a power of two.

// Precompute the sine and cosine table. Call once.
void begin();
// In-place radix-2 FFT of kSize complex values.
void transform(float (&real)[kSize], float (&imag)[kSize]);
}
