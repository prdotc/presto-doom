#pragma once

#include <cstdint>

namespace presto {
// Bits match the TCA9555 input registers after polarity inversion.
enum PadButton : uint16_t {
    Up = 1u << 1, Left = 1u << 2, Right = 1u << 3, Down = 1u << 4,
    Minus = 1u << 5, Plus = 1u << 11, B = 1u << 12, Y = 1u << 13,
    A = 1u << 14, X = 1u << 15
};

class Pad {
public:
    void init_bus();
    bool connect();
    bool poll(uint16_t &buttons);
    bool set_leds(uint8_t mask);
private:
    bool write_register(uint8_t reg, uint16_t value);
    uint8_t address = 0;
};
}
