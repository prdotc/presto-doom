#pragma once
#include <stdint.h>

/* Q12 gain per source, limited to half the available mono output range.
 * Reduce gain immediately for a transient and recover over several buffers. */
static inline int piezo_block_gain(int peak, int previous)
{
    const int maximum = 16 * 4096;
    int target = peak > 1023 ? (16383 * 4096) / peak : maximum;
    if (!previous || target <= previous) return target;
    return previous + (target - previous + 15) / 16;
}

static inline int piezo_fader(int gain, unsigned slider)
{
    return (int)(gain * slider / 10);
}

/* Reclaim unused headroom after the sliders. Per-source gains already
 * bound each contribution to 16383, so these Q12 products fit in int32. */
static inline void piezo_use_headroom(int music_peak, int effect_peak, int *mg, int *eg)
{
    int bound = (music_peak * *mg + effect_peak * *eg + 4095) / 4096;
    int boost = bound <= 16383 ? 8192 : (32767 * 4096) / bound;
    *mg = *mg * boost / 4096;
    *eg = *eg * boost / 4096;
}

static inline int16_t piezo_mix_sample(int music, int effect, int music_gain, int effect_gain)
{
    return (int16_t)((music * music_gain + effect * effect_gain) / 4096);
}

/* Raise quiet PCM toward twice its amplitude and taper the boost to zero
 * at full scale. Apply before the speaker low-pass and decimation. */
static inline int piezo_loudness(int sample)
{
    int magnitude = sample < 0 ? -sample : sample;
    int boost = (magnitude * (32768 - magnitude)) >> 15;
    return sample < 0 ? sample - boost : sample + boost;
}

/* Lift upper harmonics while leaving sustained low notes close to the old
 * mix. The one-pole low-pass runs at the mixer rate (49,716 Hz). Weight
 * the added high-pass signal by the headroom left on the current sample. */
static inline int piezo_presence(int sample, int *low_accum)
{
    int high = sample - *low_accum / 8;
    *low_accum += high;
    if (high > 32767) high = 32767;
    if (high < -32767) high = -32767;
    int magnitude = sample < 0 ? -sample : sample;
    return sample + high * (32768 - magnitude) / 32768;
}

/* Fivefold master gain up to one eighth of full scale. Above the knee,
 * taper smoothly to the PWM rail while preserving both waveform polarities. */
static inline int piezo_master_gain(int sample)
{
    int magnitude = sample < 0 ? -sample : sample;
    if (magnitude <= 4096) return 5 * sample;
    int denominator = 28672 + 10 * (magnitude - 4096);
    int remaining = 12288 * (32768 - magnitude);
    int output = 32768 - (remaining + denominator - 1) / denominator;
    return sample < 0 ? -output : output;
}

/* Binomial low-pass before 2:1 decimation. Keep phase across DMA buffers. */
struct piezo_filter {
    int a, b, c;
    unsigned phase;
};

static inline int piezo_decimate(struct piezo_filter *f, int sample, int *out)
{
    f->phase ^= 1;
    if (!f->phase) *out = (f->a + 3 * (f->b + f->c) + sample) / 8;
    f->a = f->b;
    f->b = f->c;
    f->c = sample;
    return !f->phase;
}

static inline unsigned piezo_duty(int sample, unsigned period)
{
    return ((unsigned)(sample + 32768) * period) >> 16;
}
