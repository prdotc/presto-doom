/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "chiptune.h"
#include <string.h>

/* A tick is 32 samples (~1.29 ms). Each voice carries its tick position
 * across arbitrary score callbacks and DMA block boundaries. */
enum { tick = 32 };
enum { pulse, square, triangle, bass, kick, snare, hat, tom };
typedef struct {
    uint32_t phase, step, noise;
    unsigned age, left;
    int gain, slope;
    uint16_t envelope;
    uint8_t shape, level, low, gate;
} ChipVoice;

static ChipVoice voices[chip_voices];

/* DC-balanced 8-bit waves with stepped edges to tame high harmonics on
 * the piezo. The bass adds a second harmonic to make low notes audible. */
static const int8_t waves[][32] = {
    { 48, 108, 120, 120, 120, 120, 108, 48, -18, -28, -35, -35, -35, -35, -35, -35,
     -35, -35, -35, -35, -35, -35, -35, -35, -35, -35, -35, -35, -35, -35, -28, -18 },
    { 48, 88, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 88, 48,
     -48,-88,-96,-96,-96,-96,-96,-96,-96,-96,-96,-96,-96,-96,-88,-48 },
    { 0, 15, 30, 45, 60, 75, 90,105,120,105,90,75,60,45,30,15,
      0,-15,-30,-45,-60,-75,-90,-105,-120,-105,-90,-75,-60,-45,-30,-15 },
    { 0, 24, 48, 72, 96,105,110,108,100, 86, 72, 58, 44, 33, 22, 11,
      0,-11,-22,-33,-44,-58,-72,-86,-100,-108,-110,-105,-96,-72,-48,-24 }
};

void chip_reset(void)
{
    memset(voices, 0, sizeof voices);
}

void chip_instrument(unsigned index, unsigned program, unsigned key)
{
    if (index >= chip_voices) return;
    ChipVoice *v = &voices[index];
    if (key) {
        if (key == 35 || key == 36) v->shape = kick;
        else if (key == 38 || key == 39 || key == 40) v->shape = snare;
        else if (key == 41 || key == 43 || key == 45 || key == 47 || key == 48 || key == 50)
            v->shape = tom;
        else v->shape = hat;
    } else if (program >= 32 && program < 40) v->shape = bass;
    else if ((program >= 24 && program < 32) || (program >= 80 && program < 88)) v->shape = pulse;
    else if ((program >= 40 && program < 56) || program >= 88) v->shape = triangle;
    else v->shape = square;
}

void chip_write(unsigned reg, unsigned value)
{
    /* Only carrier levels and the nine OPL2 frequency/gate pairs matter.
     * Reject register holes and initialization writes to the second bank. */
    if (reg >= 0x40 && reg <= 0x55) {
        unsigned col = reg & 7u;
        if (col >= 3 && col <= 5) {
            ChipVoice *v = &voices[((reg - 0x40) >> 3) * 3 + col - 3];
            unsigned level = 63 - (value & 63);
            v->level = (uint8_t)((level * level + 63) >> 6);
            if (v->left)
                v->slope = (v->envelope * v->level - v->gain) / (int)v->left;
        }
        return;
    }
    if (reg >= 0xa0 && reg <= 0xa8) {
        voices[reg - 0xa0].low = (uint8_t)value;
        return;
    }
    if (reg < 0xb0 || reg > 0xb8) return;
    ChipVoice *v = &voices[reg - 0xb0];
    unsigned gate = value & 32;
    if (gate) {
        /* At half the OPL sample clock the pitch table's half-frequency
         * carrier gives A4 = 580 * 2^5 * 24858 / 2^20 = 439.99 Hz. */
        uint32_t fnum = v->low | ((value & 3u) << 8);
        v->step = fnum << (12 + ((value >> 2) & 7));
        if (!v->gate) {
            v->phase = v->age = v->left = v->envelope = 0;
            v->gain = 0;
            v->noise = 0xace1u + reg;
        }
    } else if (v->gate && v->shape < kick) {
        v->left = 0;
    }
    v->gate = (uint8_t)gate;
}

static void next_tick(ChipVoice *v)
{
    unsigned age = v->age;
    if (age < 256) ++v->age;
    unsigned amp = v->envelope;
    if (v->shape >= kick) {
        /* Drum tails finish on their own, even on scores without note-off. */
        unsigned decay = v->shape == hat ? 8 : v->shape == snare ? 4 : 3;
        amp = age * decay < 256 ? 256 - age * decay : 0;
        if (v->shape == hat || v->shape == snare) amp = amp * amp >> 8;
        if (v->shape != hat) {
            unsigned hz = (v->shape == kick ? 65 : v->shape == snare ? 186 : 117)
                          + (age < 20 ? 6 * (20 - age) : 0);
            v->step = hz * (UINT32_MAX / chip_rate);
        }
    } else if (!v->gate) {
        amp = amp > 48 ? amp - 48 : 0;
    } else {
        amp = age == 0 ? 128 : age < 33 ? 258 - 2 * age : 192;
    }
    v->envelope = (uint16_t)amp;
    // Ramp through each tick instead of making a step at a note edge.
    v->slope = ((int)amp * v->level - v->gain) / tick;
    v->left = tick;
}

static inline int wave_at(const int8_t *wave, uint32_t phase)
{
    unsigned slot = phase >> 27;
    int a = wave[slot];
    int b = wave[(slot + 1) & 31];
    int fraction = (phase >> 19) & 255;
    return a + (((b - a) * fraction + 128) >> 8);
}

void chip_render(int16_t *stereo, unsigned count)
{
    while (count) {
        unsigned n = count < tick ? count : tick;
        int32_t mix[tick] = {0};
        for (unsigned k = 0; k < chip_voices; ++k) {
            ChipVoice *v = &voices[k];
            if (!v->gate && !v->gain && !v->envelope) continue;
            unsigned done = 0;
            while (done < n) {
                if (!v->left) next_tick(v);
                if (!v->envelope && !v->gain) break;
                unsigned len = n - done < v->left ? n - done : v->left;
                int gain = v->gain;
                uint32_t phase = v->phase, step = v->step;
                if (v->shape == snare || v->shape == hat) {
                    uint32_t noise = v->noise;
                    for (unsigned i = 0; i < len; ++i) {
                        int prev = (int)(noise & 255);
                        noise = (noise >> 1) ^ ((0u - (noise & 1u)) & 0xb400u);
                        int sample = (int)(noise & 255);
                        // Short, quieter hi-hat. Mix a pitched drum body
                        // into the snare so the noise is only the attack.
                        if (v->shape == hat) sample = (sample - prev) / 3;
                        else sample = (sample - 128 + wave_at(waves[triangle], phase)) / 2;
                        mix[done+i] += sample * gain;
                        phase += step;
                        gain += v->slope;
                    }
                    v->noise = noise;
                } else {
                    unsigned shape = v->shape >= kick ? triangle : v->shape;
                    const int8_t *wave = waves[shape];
                    for (unsigned i = 0; i < len; ++i) {
                        mix[done+i] += wave_at(wave, phase) * gain;
                        phase += step;
                        gain += v->slope;
                    }
                }
                v->phase = phase;
                done += len;
                v->left -= len;
                v->gain = v->left ? gain : v->envelope * v->level;
            }
        }
        for (unsigned i = 0; i < n; ++i) {
            // Keep 8-bit timbres but retain the low bits when summing voices.
            // 9 voices * 128 * 63 * 256 / 1024 fits comfortably in int16_t.
            stereo[2*i] = stereo[2*i+1] = (int16_t)(mix[i] / 1024);
        }
        stereo += 2*n;
        count -= n;
    }
}
