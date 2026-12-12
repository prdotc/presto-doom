#include <assert.h>
#include "frame_pacing.h"

int main(void)
{
    PrestoFrameClock clock = {0};
    for (unsigned i = 1; i <= 3600; ++i) {
        presto_advance_frame(&clock, clock.deadline);
        assert(clock.deadline == (uint64_t)i * 1000000 / 60);
    }
    uint64_t restart = clock.deadline + 500000;
    presto_advance_frame(&clock, restart);
    assert(clock.deadline == restart + 16666);
    return 0;
}
