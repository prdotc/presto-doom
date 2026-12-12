#include "replay_stats.h"
#include <assert.h>

int main(void)
{
    ReplayStats stats = {0};
    uint32_t now = UINT32_MAX - 10000;
    replay_frame(&stats, now);
    assert(stats.frames == 1 && stats.late == 0);
    for (unsigned i = 0; i < 100; ++i) {
        now += i < 95 ? 16667 : i < 99 ? 28571 : 130001;
        replay_frame(&stats, now);
    }
    assert(stats.frames == 101 && stats.late == 1);
    assert(stats.last_us - stats.first_us == 95 * 16667 + 4 * 28571 + 130001);
    assert(replay_percentile(&stats, 95) == 17);
    assert(replay_percentile(&stats, 99) == 29);
    assert(replay_percentile(&stats, 100) == 128);
    assert(stats.worst_us == 130001);
    replay_frame(&stats, now + 28572);
    assert(stats.late == 2);
    return 0;
}
