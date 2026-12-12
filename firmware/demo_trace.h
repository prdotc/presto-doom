#pragma once

#include <stdint.h>

// Screen order after a watchdog reset, first row at the top.
struct DemoFaultReport {
    uint32_t phase, pc, frames, cfsr, bfar, r0, r1, lr, initial_bitmap;
};
