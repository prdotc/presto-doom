#include "qwst_pad.hpp"
#include "pico/stdlib.h"
#include "st7701.hpp"
#include "video.h"

namespace {
using namespace pimoroni;

// Single immutable test frame. The PIO palette lookup needs 1 KiB alignment.
alignas(1024) uint32_t palette[VIDEO_PALETTE_SIZE];
uint16_t frame[VIDEO_PANEL_WIDTH * VIDEO_PANEL_HEIGHT / 2];
uint8_t row[VIDEO_SOURCE_WIDTH];

void prepare_frame()
{
    const uint8_t bars[VIDEO_PALETTE_SIZE * 3] = {
        0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255
    };
    video_panel_palette(bars, palette);
    auto *indices = reinterpret_cast<uint8_t *>(frame);
    for (unsigned y = 0; y < VIDEO_VIEW_HEIGHT; ++y) {
        for (unsigned x = 0; x < VIDEO_SOURCE_WIDTH; ++x) {
            row[x] = 1 + x / 80;
        }
        video_scale_row(row, indices + (y + VIDEO_TOP_BAR) * VIDEO_PANEL_WIDTH);
    }
}
}

int main()
{
    prepare_frame();
    gpio_init(28);
    gpio_put(28, true);
    gpio_set_dir(28, GPIO_OUT);
    pimoroni::ST7701 display(VIDEO_PANEL_WIDTH, VIDEO_PANEL_HEIGHT,
        pimoroni::ROTATE_0, {spi1, 28, 26, 27, pimoroni::PIN_UNUSED, pimoroni::PIN_UNUSED, 45},
        frame, palette);
    display.init();
    display.set_backlight(160);
    presto::Pad pad;
    pad.init_bus();
    bool connected = false;
    uint8_t previous = 0;
    for (;;) {
        if (!connected) {
            connected = pad.connect();
            previous = 0;
            if (!connected) {
                sleep_ms(500);
                continue;
            }
        }
        uint16_t buttons = 0;
        connected = pad.poll(buttons);
        uint8_t leds = ((buttons & presto::A) ? 1 : 0)
                     | ((buttons & presto::B) ? 2 : 0)
                     | ((buttons & presto::X) ? 4 : 0)
                     | ((buttons & presto::Y) ? 8 : 0);
        if (connected && previous != leds) {
            connected = pad.set_leds(leds);
            previous = leds;
        }
        sleep_ms(16);
    }
}
