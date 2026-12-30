#include "microphone.h"

#include <driver/i2s.h>
#include <math.h>

namespace {
constexpr i2s_port_t kPort = I2S_NUM_0;
constexpr int kSckPin = 4;
constexpr int kWsPin = 5;
constexpr int kSdPin = 6;
constexpr size_t kFramesPerRead = 128;

bool ready = false;
int32_t history[microphone::kHistory] = {};
size_t writeIndex = 0;

// Statistics. Both I2S slots are tracked to expose L/R wiring mistakes.
uint32_t count = 0;
int64_t sum = 0;
uint64_t sumSquares = 0;
int32_t lowest = 0;
int32_t highest = 0;
int32_t otherSlotPeak = 0;

void resetStats() {
    count = 0;
    sum = 0;
    sumSquares = 0;
    lowest = INT32_MAX;
    highest = INT32_MIN;
    otherSlotPeak = 0;
}
}

namespace microphone {
bool begin() {
    i2s_config_t config = {};
    config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
    config.sample_rate = kSampleRate;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    // The DMA fills these buffers in the background: 8 x 256 frames = 64 ms.
    config.dma_buf_count = 8;
    config.dma_buf_len = 256;

    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = kSckPin;
    pins.ws_io_num = kWsPin;
    pins.data_out_num = I2S_PIN_NO_CHANGE;
    pins.data_in_num = kSdPin;

    ready = i2s_driver_install(kPort, &config, 0, nullptr) == ESP_OK
            && i2s_set_pin(kPort, &pins) == ESP_OK;
    resetStats();
    return ready;
}

void poll() {
    if (!ready) return;
    static int32_t raw[kFramesPerRead * 2];
    size_t bytes = 0;
    while (i2s_read(kPort, raw, sizeof(raw), &bytes, 0) == ESP_OK && bytes > 0) {
        const size_t frames = bytes / (2 * sizeof(int32_t));
        for (size_t i = 0; i < frames; ++i) {
            // The 24-bit sample arrives in the top bits of a 32-bit slot.
            // The mic drives only one slot, so take whichever carries signal.
            const int32_t first = raw[2 * i] >> 8;
            const int32_t second = raw[2 * i + 1] >> 8;
            const bool useSecond = abs(second) > abs(first);
            const int32_t sample = useSecond ? second : first;
            const int32_t other = useSecond ? first : second;

            history[writeIndex] = sample;
            writeIndex = (writeIndex + 1) % kHistory;
            ++count;
            sum += sample;
            sumSquares += static_cast<int64_t>(sample) * sample;
            lowest = min(lowest, sample);
            highest = max(highest, sample);
            otherSlotPeak = max(otherSlotPeak, static_cast<int32_t>(abs(other)));
        }
        if (bytes < sizeof(raw)) break;
    }
}

void latest(int32_t (&samples)[kHistory]) {
    for (size_t i = 0; i < kHistory; ++i) {
        samples[i] = history[(writeIndex + i) % kHistory];
    }
}

void printStats(Print& output) {
    if (!ready) {
        output.println("Microphone: I2S driver failed to start");
        return;
    }
    if (count == 0) {
        output.println("Microphone: no samples yet");
        return;
    }
    const double mean = static_cast<double>(sum) / count;
    const double meanSquare = static_cast<double>(sumSquares) / count;
    const double rms = sqrt(max(0.0, meanSquare - mean * mean));
    output.printf("Microphone: %lu samples, min %ld, max %ld, mean %.0f, "
                  "rms %.0f, other slot peak %ld\n",
                  static_cast<unsigned long>(count), static_cast<long>(lowest),
                  static_cast<long>(highest), mean, rms,
                  static_cast<long>(otherSlotPeak));
    resetStats();
}
}
