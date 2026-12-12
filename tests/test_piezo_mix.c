#include "piezo_mix.h"
#include <assert.h>

int main(void)
{
    assert(piezo_loudness(0) == 0);
    assert(piezo_loudness(8192) == 14336);
    int previous = -32768;
    for (int x = -32768; x <= 32767; ++x) {
        int y = piezo_loudness(x);
        assert(y >= previous && y <= 32767);
        if (x > 0) assert(y >= x && piezo_loudness(-x) == -y);
        previous = y;
    }
    assert(previous == 32767);
    previous = -32768;
    for (int x = -32768; x <= 32767; ++x) {
        int y = piezo_master_gain(x);
        assert(y >= previous && y <= 32767);
        if (x >= -4096 && x <= 4096) assert(y == 5 * x);
        if (x > 0) assert(y >= x && piezo_master_gain(-x) == -y);
        previous = y;
    }
    assert(piezo_master_gain(-32768) == -32768 && previous == 32767);
    int low = 0;
    assert(piezo_presence(0, &low) == 0);
    assert(piezo_presence(4096, &low) > 4096);
    for (int i = 0; i < 128; ++i) piezo_presence(4096, &low);
    assert(piezo_presence(4096, &low) == 4096);
    for (int x = -32768; x <= 32767; ++x) {
        int from_min = -32768 * 8, from_max = 32767 * 8;
        assert(piezo_presence(x, &from_min) <= 32767);
        assert(piezo_presence(x, &from_max) >= -32768);
    }
    struct piezo_filter filter = {0};
    int sample = 0;
    for (int i = 0; i < 20; ++i) {
        assert(piezo_decimate(&filter, (i & 1) ? 32767 : -32767, &sample) == (i & 1));
        if (i >= 3) assert(sample == 0);
    }
    for (int i = 0; i < 4; ++i) piezo_decimate(&filter, -12345, &sample);
    assert(sample == -12345);
    assert(piezo_duty(-32768, 6034) == 0);
    assert(piezo_duty(0, 6034) == 3017);
    assert(piezo_duty(32767, 6034) == 6033);
    int gain = piezo_block_gain(1023, 0);
    assert(gain == 16 * 4096);
    int last = -1;
    for (unsigned v = 0; v <= 10; ++v) {
        int m = piezo_fader(gain, v);
        int out = piezo_mix_sample(1023, 1023, m, 0);
        assert(out > last && out == piezo_mix_sample(1023, 1023, 0, m));
        assert(piezo_mix_sample(1023, -1023, m, m) == 0);
        last = out;
    }
    assert(piezo_mix_sample(123, 4567, 0, 0) == 0);
    for (int peak = 1; peak <= 131072; ++peak) {
        int g = piezo_block_gain(peak, gain);
        assert((long)g * peak * 2 <= 32766L * 4096);
        assert(piezo_mix_sample(peak, peak, g, g) >= 0);
        assert(piezo_mix_sample(-peak, -peak, g, g) <= 0);
        assert(piezo_block_gain(0, g) >= g);
        for (unsigned v = 0; v <= 10; ++v) {
            int mg = g, eg = piezo_fader(g, v);
            piezo_use_headroom(peak, peak, &mg, &eg);
            if (!v) assert(mg == 2 * g && eg == 0);
            assert((int64_t)peak * (mg + eg) <= 32767LL * 4096);
        }
    }
}
