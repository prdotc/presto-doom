#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "pico/time.h"
#include "ws2812.pio.h"

namespace {
PIO pio;
unsigned sm;
}

void presto_rear_init()
{
    constexpr unsigned pin = 33;
    unsigned offset;
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &pio,
            &sm, &offset, pin, 1, true)) {
        pio = nullptr;
        return;
    }
    pio_gpio_init(pio, pin);
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
    auto cfg = ws2812_program_get_default_config(offset);
    sm_config_set_sideset_pins(&cfg, pin);
    sm_config_set_out_shift(&cfg, false, true, 24);
    sm_config_set_fifo_join(&cfg, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&cfg, clock_get_hz(clk_sys) / 8000000.0f);
    pio_sm_init(pio, sm, offset, &cfg);
    pio_sm_set_enabled(pio, sm, true);
}

void presto_rear_update(const uint16_t *panel)
{
    static uint32_t last;
    uint32_t now = time_us_32();
    if (!pio || now - last < 40000) return;
    last = now;
    constexpr unsigned positions[][2] = {
        {192,168}, {192,96}, {192,24}, {96,24}, {16,24}, {16,96}, {16,168}
    };
    for (const auto &pos : positions) {
        unsigned r = 0, g = 0, b = 0;
        for (unsigned dy = 0; dy < 32; dy += 8) {
            for (unsigned dx = 0; dx < 32; dx += 8) {
                unsigned c = __builtin_bswap16(panel[(pos[1]+dy)*240 + pos[0]+dx]);
                r += (c >> 11) & 31;
                g += (c >> 5) & 63;
                b += c & 31;
            }
        }
        pio_sm_put(pio, sm, ((g / 16) << 24) | ((r / 8) << 16) | ((b / 8) << 8));
    }
}
