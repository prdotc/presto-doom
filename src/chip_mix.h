/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef PRESTO_CHIP_MIX_H
#define PRESTO_CHIP_MIX_H

#include <stdint.h>

/* At a block boundary previous is the last sample of the old ADPCM
 * block. This keeps interpolation continuous without a lookahead buffer. */
static inline int chip_effect(const int8_t *block, int previous, uint32_t offset,
                              int volume)
{
    unsigned i = offset >> 16;
    int a = i ? block[i - 1] : previous;
    int fraction = (offset >> 8) & 255;
    int sample = a * 256 + (block[i] - a) * fraction;
    return sample * volume / 512;
}

/* Leave the middle of the waveform linear. The soft knee approaches
 * 15/16 of the PWM range even if all eight effects peak together. */
static inline int chip_limit(int input)
{
    enum { knee = 18432, room = 12288 };
    int magnitude = input < 0 ? -input : input;
    if (magnitude <= knee) return input;
    int level = knee + room - room * room / (room + magnitude - knee);
    return input < 0 ? -level : level;
}

struct chip_mix_state {
    int low, delay[8];
    int effects[8], envelope;
    unsigned cursor;
    int previous, second, third;
};

/* The samples have sharper attacks than the synth. Use a much smaller
 * treble boost and follow loud passages before the shared peak limiter.
 * Track the input before the volume control so gain can't undo the slider. */
static inline int chip_effects_mix(struct chip_mix_state *state, unsigned cursor,
                                   int input, int volume)
{
    int signal = 3 * state->effects[cursor ^ 4u] - input - state->effects[cursor];
    state->effects[cursor] = input;
    int peak = signal < 0 ? -signal : signal;
    int envelope = state->envelope;
    // Fast attack, ~5 ms release at 24,858 Hz. Round toward the target.
    if (peak > envelope) envelope += (peak - envelope + 1) / 2;
    else envelope -= (envelope - peak + 127) / 128;
    state->envelope = envelope;
    if (!signal) return 0;

    // Q5 gain. Even at volume 25 the maximum gain (2666) times the
    // eight-channel signal bound (5 * 8 * 128 * 127) fits in int32_t.
    int gain = volume * (5120 * 32) / (1536 + envelope);
    return signal * gain / 32;
}

static inline void chip_mix(struct chip_mix_state *state, int16_t *stereo,
                            const int32_t *effects, unsigned count,
                            unsigned music, unsigned sfx)
{
    // Fixed faders preserve distance and dynamics across mixer blocks.
    if (music > 10) music = 10;
    if (sfx > 10) sfx = 10;
    // Gains in half units. Step 1 sits halfway between 4x and 8x.
    static const uint8_t music_gain[] = {0, 12, 16, 20, 22, 24, 26, 28, 30, 32, 34};
    int mg = music_gain[music];
    // Keep quiet steps available below the default effects level.
    int eg = sfx <= 5 ? (int)(sfx * (sfx + 1) / 2) : 5 + 2 * (int)sfx;
    int low = state->low;
    unsigned cursor = state->cursor;
    int previous = state->previous, second = state->second, third = state->third;
    // Clear delayed input on mute. The final average ramps down as before.
    if (count && !mg) {
        low = 0;
        for (unsigned i = 0; i < 8; ++i) state->delay[i] = 0;
    }
    if (count && !eg) {
        state->envelope = 0;
        for (unsigned i = 0; i < 8; ++i) state->effects[i] = 0;
    }
    for (unsigned i = 0; i < count; ++i) {
        int in = stereo[2*i] * mg / 2;
        low = (low + in) / 2;
        // Compare the centre sample with its neighbours four samples away.
        // The boost peaks at rate/8 (~3.1 kHz) and cancels at DC and rate/4.
        // Delay the dry signal equally so the two paths stay in phase.
        int centre = state->delay[cursor ^ 4u];
        int band = 2 * centre - low - state->delay[cursor];
        state->delay[cursor] = low;
        int sound = eg ? chip_effects_mix(state, cursor, effects[i], eg) : 0;
        cursor = (cursor + 1) & 7u;
        int limited = chip_limit(3 * centre + 16 * band + sound);
        // Four-sample average rejects sharp edges. Even a full polarity
        // reversal changes the output by at most 15360 in one sample.
        int16_t out = (int16_t)((limited + previous + second + third) / 4);
        stereo[2*i] = stereo[2*i+1] = out;
        third = second;
        second = previous;
        previous = limited;
    }
    state->low = low;
    state->cursor = cursor;
    state->previous = previous;
    state->second = second;
    state->third = third;
}

#endif
