// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdbool.h>
#include <stdint.h>

// The row-address DMA completes 480 physical transfers per refresh. A
// logical panel row is read twice. Use unsigned elapsed counts so subtraction
// remains valid if a counter wraps during a frame.
enum { scan_height = 480 };

static inline uint32_t scan_origin(uint32_t completed)
{
    return completed - completed % scan_height;
}

static inline bool scan_can_write(uint32_t origin, uint32_t completed, unsigned end)
{
    return completed - origin >= end * 2u;
}

// Count conservatively. A physical row can already be in flight while
// the row-address DMA still reports only its completed predecessors.
static inline bool scan_deadline_passed(uint32_t origin, uint32_t completed, unsigned first)
{
    return completed - origin >= scan_height + first * 2u;
}
