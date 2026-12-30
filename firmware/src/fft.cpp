#include "fft.h"

#include <math.h>

namespace {
float cosTable[fft::kSize / 2];
float sinTable[fft::kSize / 2];
}

namespace fft {
void begin() {
    for (size_t i = 0; i < kSize / 2; ++i) {
        const float angle = -2.0f * PI * i / kSize;
        cosTable[i] = cosf(angle);
        sinTable[i] = sinf(angle);
    }
}

// Cooley-Tukey: reorder the input by bit-reversed index, then combine small
// transforms into larger ones. Cost grows as N log N instead of N squared.
void transform(float (&real)[kSize], float (&imag)[kSize]) {
    for (size_t i = 1, j = 0; i < kSize; ++i) {
        size_t bit = kSize >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j |= bit;
        if (i < j) {
            const float r = real[i];
            real[i] = real[j];
            real[j] = r;
            const float m = imag[i];
            imag[i] = imag[j];
            imag[j] = m;
        }
    }
    for (size_t length = 2; length <= kSize; length <<= 1) {
        const size_t half = length / 2;
        const size_t step = kSize / length;
        for (size_t start = 0; start < kSize; start += length) {
            for (size_t k = 0; k < half; ++k) {
                const float c = cosTable[k * step];
                const float s = sinTable[k * step];
                const size_t a = start + k;
                const size_t b = a + half;
                const float tr = real[b] * c - imag[b] * s;
                const float ti = real[b] * s + imag[b] * c;
                real[b] = real[a] - tr;
                imag[b] = imag[a] - ti;
                real[a] += tr;
                imag[a] += ti;
            }
        }
    }
}
}
