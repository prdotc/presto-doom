#ifndef PRESTO_FRAME_PACING_H
#define PRESTO_FRAME_PACING_H

#include <stdint.h>

typedef struct {
    uint64_t deadline;
    unsigned remainder;
} PrestoFrameClock;

static inline void presto_advance_frame(PrestoFrameClock *clock, uint64_t now)
{
    if (now > clock->deadline + 16667) clock->deadline = now;
    clock->deadline += 16666;
    clock->remainder += 40;
    if (clock->remainder >= 60) {
        ++clock->deadline;
        clock->remainder -= 60;
    }
}

#endif
