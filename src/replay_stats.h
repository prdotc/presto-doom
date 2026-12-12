#pragma once
#include <stdint.h>

typedef struct {
    uint32_t frames, late, first_us, last_us, worst_us;
    uint32_t ms[129]; /* Upper millisecond bounds, last bin is overflow. */
} ReplayStats;

static inline void replay_frame(ReplayStats *s, uint32_t now)
{
    if (s->frames++) {
        uint32_t delta = now - s->last_us;
        uint32_t ms = delta / 1000 + (delta % 1000 != 0);
        ++s->ms[ms < 128 ? ms : 128];
        if (delta > 1000000 / 35) ++s->late;
        if (delta > s->worst_us) s->worst_us = delta;
    } else {
        s->first_us = now;
    }
    s->last_us = now;
}

static inline unsigned replay_percentile(const ReplayStats *s, unsigned percent)
{
    unsigned rank = ((s->frames - 1) * percent + 99) / 100;
    for (unsigned ms = 0; ms < 128; ++ms) {
        if (rank <= s->ms[ms]) return ms;
        rank -= s->ms[ms];
    }
    return 128;
}
