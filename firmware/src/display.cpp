#include "display.h"
#include "display_pins.h"


namespace {
// LovyanGFX describes hardware as two objects: the SPI bus and the panel on it.
class Screen : public lgfx::LGFX_Device {
    lgfx::Panel_ILI9341 panel_;
    lgfx::Bus_SPI bus_;

public:
    Screen() {
        auto bus = bus_.config();
        bus.spi_host = SPI2_HOST;
        bus.spi_mode = 0;
        // Raised from 20 MHz after it proved stable; lower again if pixels glitch.
        bus.freq_write = 40000000;
        bus.freq_read = 10000000;
        bus.spi_3wire = false;
        bus.dma_channel = SPI_DMA_CH_AUTO;
        bus.pin_sclk = display_pins::kSclk;
        bus.pin_mosi = display_pins::kMosi;
        bus.pin_miso = display_pins::kMiso;
        bus.pin_dc = display_pins::kDc;
        bus_.config(bus);
        panel_.setBus(&bus_);

        auto panel = panel_.config();
        panel.pin_cs = display_pins::kCs;
        panel.pin_rst = display_pins::kReset;
        panel.pin_busy = -1;
        panel.readable = true;
        panel.bus_shared = false;  // Touch and SD card are not connected.
        panel_.config(panel);
        setPanel(&panel_);
    }
};

Screen screen;
bool initialized = false;
uint8_t readBack[3] = {0, 0, 0};
bool readBackMatches = false;

// Write a known color and read it from panel memory. This exercises MISO too,
// so a mismatch can mean a bad MISO wire even when the picture looks correct.
void checkReadBack() {
    screen.fillRect(0, 0, 4, 4, screen.color888(255, 0, 0));
    const auto pixel = screen.readPixelRGB(1, 1);
    readBack[0] = pixel.R8();
    readBack[1] = pixel.G8();
    readBack[2] = pixel.B8();
    readBackMatches = readBack[0] > 200 && readBack[1] < 60 && readBack[2] < 60;
}
}

namespace display {
bool begin() {
    initialized = screen.init();
    if (!initialized) return false;
    screen.setRotation(1);  // Landscape, 320x240.
    checkReadBack();
    return true;
}

lgfx::LGFX_Device& device() {
    return screen;
}

void printResult(Print& output) {
    if (!initialized) {
        output.println("Display: initialization failed");
        return;
    }
    output.printf("Display pixel read-back (wrote 255,0,0): %u,%u,%u - %s\n",
                  readBack[0], readBack[1], readBack[2],
                  readBackMatches ? "MATCH" : "NO MATCH");
}
}
