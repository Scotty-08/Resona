#include "spectrum_source.h"
#include "fft.h"
#include "microphone.h"

#include <math.h>

namespace {
static_assert(fft::kSize == microphone::kHistory, "FFT needs one history block");

constexpr float kHzPerBin = static_cast<float>(microphone::kSampleRate) / fft::kSize;
constexpr float kLowestHz = 60.0f;
constexpr float kHighestHz = 15000.0f;
// Levels are decibels relative to a full-scale sine wave. Each bar's floor is
// about 5 dB above what was measured in this room when quiet, so background
// noise stays near zero. A different room may need different values.
constexpr float kFloorDb[spectrum_source::kBandCount] = {
    -48, -58, -61, -62, -64, -62, -62, -61, -68, -74,
    -76, -78, -81, -81, -83, -84, -84, -82, -82, -78};
constexpr float kRangeDb = 40.0f;  // Floor to full-height bar.
constexpr float kPeakThresholdDb = -60.0f;
constexpr size_t kFirstPeakBin = 4;  // 125 Hz; below this is mostly room rumble.
constexpr float kBassThresholdDb = -45.0f;

float window[fft::kSize];
float real[fft::kSize];
float imag[fft::kSize];
int bandStart[spectrum_source::kBandCount + 1];
float bassAverage = 0.0f;
float selfTestHz = 0.0f;
// Loudest values since the last report, used to choose the display range.
float bandMaxDb[spectrum_source::kBandCount];
float loudestDb = -200.0f;
float loudestHz = 0.0f;

void resetLoudest() {
    for (float& value : bandMaxDb) value = -200.0f;
    loudestDb = -200.0f;
    loudestHz = 0.0f;
}

float toDb(float magnitude) {
    // A full-scale sine through a Hann window peaks at amplitude * N / 4.
    constexpr float kFullScale = 8388608.0f * fft::kSize / 4.0f;
    return 20.0f * log10f(magnitude / kFullScale + 1e-9f);
}

// Window the samples, transform them, and leave magnitudes in real[].
void magnitudes(const int32_t (&samples)[fft::kSize]) {
    int64_t sum = 0;
    for (int32_t value : samples) sum += value;
    const float offset = static_cast<float>(sum) / fft::kSize;
    for (size_t i = 0; i < fft::kSize; ++i) {
        real[i] = (samples[i] - offset) * window[i];
        imag[i] = 0.0f;
    }
    fft::transform(real, imag);
    for (size_t i = 0; i < fft::kSize / 2; ++i) {
        real[i] = sqrtf(real[i] * real[i] + imag[i] * imag[i]);
    }
}

float peakFrequency(float thresholdDb = kPeakThresholdDb) {
    size_t best = kFirstPeakBin;
    for (size_t i = kFirstPeakBin + 1; i < fft::kSize / 2 - 1; ++i) {
        if (real[i] > real[best]) best = i;
    }
    if (toDb(real[best]) < thresholdDb) return 0.0f;
    // Fit a parabola through the peak and its neighbors to refine the estimate.
    const float left = real[best - 1];
    const float right = real[best + 1];
    const float curve = left - 2.0f * real[best] + right;
    float shift = curve == 0.0f ? 0.0f : 0.5f * (left - right) / curve;
    shift = constrain(shift, -0.5f, 0.5f);
    return (best + shift) * kHzPerBin;
}
}

namespace spectrum_source {
void begin() {
    fft::begin();
    for (size_t i = 0; i < fft::kSize; ++i) {
        // Hann window: fade both ends to reduce leakage between frequencies.
        window[i] = 0.5f - 0.5f * cosf(2.0f * PI * i / (fft::kSize - 1));
    }
    // Space band edges logarithmically, because we hear pitch that way.
    for (int band = 0; band <= kBandCount; ++band) {
        const float hz = kLowestHz * powf(kHighestHz / kLowestHz,
                                          static_cast<float>(band) / kBandCount);
        int bin = static_cast<int>(hz / kHzPerBin + 0.5f);
        // Low bands are narrower than one bin; give each at least one.
        if (band > 0 && bin <= bandStart[band - 1]) bin = bandStart[band - 1] + 1;
        bandStart[band] = bin;
    }

    static int32_t tone[fft::kSize];
    for (size_t i = 0; i < fft::kSize; ++i) {
        tone[i] = 1000000 * sinf(2.0f * PI * 1000.0f * i / microphone::kSampleRate);
    }
    magnitudes(tone);
    selfTestHz = peakFrequency();
    resetLoudest();
}

void read(Analysis& result) {
    static int32_t samples[fft::kSize];
    microphone::latest(samples);
    magnitudes(samples);

    for (int band = 0; band < kBandCount; ++band) {
        float loudest = 0.0f;
        for (int bin = bandStart[band]; bin < bandStart[band + 1]; ++bin) {
            loudest = max(loudest, real[bin]);
        }
        bandMaxDb[band] = max(bandMaxDb[band], toDb(loudest));
        const float level = (toDb(loudest) - kFloorDb[band]) / kRangeDb;
        result.levels[band] = constrain(level, 0.0f, 1.0f);
    }

    result.peakHz = peakFrequency();
    const float hz = peakFrequency(-200.0f);
    const float db = toDb(real[static_cast<int>(hz / kHzPerBin + 0.5f)]);
    if (db > loudestDb) {
        loudestDb = db;
        loudestHz = hz;
    }

    // A bass hit is loud low-frequency content well above its recent average.
    float bass = 0.0f;
    for (int bin = 2; bin <= static_cast<int>(250.0f / kHzPerBin); ++bin) {
        bass = max(bass, real[bin]);
    }
    result.bass = toDb(bass) > kBassThresholdDb && bass > 2.0f * bassAverage;
    bassAverage = 0.95f * bassAverage + 0.05f * bass;
}

void printResult(Print& output) {
    output.printf("FFT self-test (1000 Hz tone): %.1f Hz; loudest since last "
                  "report: %.0f Hz at %.0f dB\n", selfTestHz, loudestHz, loudestDb);
    output.print("Band max dB, low to high:");
    for (float value : bandMaxDb) output.printf(" %.0f", value);
    output.println();
    resetLoudest();
}
}
