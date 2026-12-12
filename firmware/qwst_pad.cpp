#include "qwst_pad.hpp"

#include "hardware/i2c.h"
#include "hardware/gpio.h"

namespace presto {
void Pad::init_bus()
{
    i2c_init(i2c0, 400000);
    for (uint pin = 40; pin <= 41; ++pin) {
        gpio_set_function(pin, GPIO_FUNC_I2C);
        gpio_pull_up(pin);
    }
}

bool Pad::write_register(uint8_t reg, uint16_t value)
{
    const uint8_t data[] = {reg, uint8_t(value), uint8_t(value >> 8)};
    return i2c_write_timeout_us(i2c0, address, data, sizeof data, false, 1000) == 3;
}

bool Pad::connect()
{
    for (address = 0x21; address <= 0x27; address += 2) {
        // Preload inactive LED levels before switching the pins to outputs.
        if (set_leds(0) && write_register(4, 0xf83f) && write_register(6, 0xf93f)) {
            return true;
        }
    }
    address = 0;
    return false;
}

bool Pad::poll(uint16_t &buttons)
{
    uint8_t reg = 0, input[2];
    buttons = 0;
    if (!address || i2c_write_timeout_us(i2c0, address, &reg, 1, true, 1000) != 1 ||
        i2c_read_timeout_us(i2c0, address, input, 2, false, 1000) != 2) {
        return false;
    }
    buttons = uint16_t(input[0] | (input[1] << 8)) & 0xf83e;
    return true;
}

bool Pad::set_leds(uint8_t mask)
{
    unsigned off = ~mask;
    return address && write_register(2, ((off & 3) << 6) | ((off & 12) << 7));
}
}
