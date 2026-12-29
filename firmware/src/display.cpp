#include "display.h"
#include "display_pins.h"

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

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
        // Conservative for jumper wires; raise only after the picture is stable.
        bus.freq_write = 20000000;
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

constexpr int kMarkerSize = 16;
constexpr int kMarkerY = 200;
int markerX = 8;
int markerStep = 3;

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

void drawTestPattern() {
    screen.fillScreen(TFT_BLACK);
    screen.drawRect(0, 0, screen.width(), screen.height(), TFT_WHITE);
    screen.setTextColor(TFT_WHITE);
    screen.setTextSize(3);
    screen.drawString("Resona", 12, 12);
    screen.setTextSize(1);
    screen.drawString("Top-left text. Each bar should match its label.", 12, 44);

    const char* names[] = {"RED", "GREEN", "BLUE", "WHITE"};
    // uint16_t matters: LovyanGFX reads uint32_t as 24-bit color, not RGB565.
    const uint16_t colors[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE};
    screen.setTextSize(2);
    for (int i = 0; i < 4; ++i) {
        const int x = 12 + i * 76;
        screen.fillRect(x, 70, 68, 90, colors[i]);
        screen.drawString(names[i], x + 4, 168);
    }
}
}

namespace display {
void begin() {
    initialized = screen.init();
    if (!initialized) return;
    screen.setRotation(1);  // Landscape, 320x240.
    checkReadBack();
    drawTestPattern();
}

void update() {
    if (!initialized) return;
    screen.fillRect(markerX, kMarkerY, kMarkerSize, kMarkerSize, TFT_BLACK);
    markerX += markerStep;
    if (markerX <= 4 || markerX >= screen.width() - kMarkerSize - 4) {
        markerStep = -markerStep;
    }
    screen.fillRect(markerX, kMarkerY, kMarkerSize, kMarkerSize, TFT_YELLOW);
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
