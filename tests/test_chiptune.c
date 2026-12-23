/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "chiptune.h"
#include "chip_mix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const unsigned carrier[] = {0x43,0x44,0x45,0x4b,0x4c,0x4d,0x53,0x54,0x55};
static int16_t pcm[2 * chip_rate];

static void note(unsigned slot, unsigned program, unsigned drum)
{
    chip_instrument(slot, program, drum);
    chip_write(carrier[slot], 0);
    // A4 from the DMX pitch table, F-number 580 and block 5.
    chip_write(0xa0 + slot, 0x44);
    chip_write(0xb0 + slot, 0x36);
}

static unsigned crossings(unsigned frames)
{
    unsigned count = 0;
    for (unsigned i = 0; i < frames; ++i) {
        assert(pcm[2*i] == pcm[2*i+1]);
        // 8-bit waves retain sub-step precision through the voice mixer.
        assert(pcm[2*i] >= -18144 && pcm[2*i] <= 18144);
        if (i && pcm[2*i-2] <= 0 && pcm[2*i] > 0) ++count;
    }
    return count;
}

static void expect_silence(void)
{
    memset(pcm, 0x5a, sizeof pcm);
    chip_render(pcm, 256);
    for (unsigned i = 0; i < 512; ++i) assert(pcm[i] == 0);
    assert(pcm[512] == 0x5a5a);
}

static void check_pitch_and_gain(void)
{
    for (unsigned i = 0; i < chip_voices; ++i) {
        chip_reset();
        note(i, 0, 0);
        chip_write(0x40, 63);  // modulator
        chip_write(0x46, 63);  // hole
        chip_write(0x100 + carrier[i], 63);
        chip_write(0x1b0 + i, 0);
        chip_render(pcm, chip_rate);
        unsigned hz = crossings(chip_rate);
        assert(hz == 439 || hz == 440);
        chip_write(0xb0 + i, 0x3a);  // octave up with gate held
        chip_render(pcm, chip_rate);
        hz = crossings(chip_rate);
        assert(hz == 879 || hz == 880);
        chip_write(carrier[i], 63);
        chip_render(pcm, 32);  // finish the gain ramp
        expect_silence();
        chip_write(carrier[i], 0);
        chip_render(pcm, 256);
        assert(crossings(256) > 0);
        chip_write(0xb0 + i, 0x1a);
        chip_render(pcm, 256);
        expect_silence();
    }
}

static void check_drums(void)
{
    const unsigned keys[] = {36, 38, 42, 45};
    for (unsigned i = 0; i < sizeof keys / sizeof *keys; ++i) {
        chip_reset();
        note(0, 0, keys[i]);
        chip_render(pcm, 4096);
        assert(crossings(4096) > 0);
        expect_silence();  // no note-off required
        chip_write(0xb0, 0);
        note(0, 0, keys[i]);
        chip_render(pcm, 32);
        assert(pcm[2] != 0 || pcm[32] != 0);
    }
}

static void chord(void)
{
    chip_reset();
    for (unsigned i = 0; i < chip_voices; ++i) {
        note(i, i * 8, i < 6 ? 0 : 30 + i * 2);
        chip_write(carrier[i], 4 * i);
        chip_write(0xb0 + i, 0x26 + 4 * (i % 6));
    }
}

static void check_split_buffers(void)
{
    const unsigned blocks[] = {1, 17, 33, 256};
    int16_t split[2 * 4096];
    chord();
    chip_render(pcm, 4096);
    assert(crossings(4096) > 0);
    chord();
    chip_render(NULL, 0);
    for (unsigned offset = 0, i = 0; offset < 4096; ++i) {
        unsigned n = blocks[i % 4];
        if (n > 4096 - offset) n = 4096 - offset;
        chip_render(split + 2 * offset, n);
        offset += n;
    }
    assert(memcmp(split, pcm, sizeof split) == 0);
    chip_reset();
    expect_silence();
}

static void check_wave_edges(void)
{
    chip_reset();
    note(0, 0, 0);
    chip_render(pcm, 128);
    assert(pcm[0] == 0);
    int substeps = 0;
    for (int i = 1; i < 128; ++i) {
        int delta = pcm[2*i] - pcm[2*i-2];
        assert(delta > -1000 && delta < 1000);
        if (pcm[2*i] % 256) ++substeps;
    }
    assert(substeps > 64);
    // One quiet triangle voice used to vanish when the mix was rounded
    // down to 8 bits before the volume slider.
    chip_reset();
    note(0, 48, 0);
    chip_write(0x43, 62);
    chip_render(pcm, 1024);
    assert(crossings(1024) >= 17);
}

static void check_effect_interpolation(void)
{
    const int8_t samples[] = {-128, 127, -53, 64};
    // Splitting a sound into two ADPCM blocks must not change the output.
    for (unsigned phase = 0; phase < 2 * 65536; phase += 256) {
        assert(chip_effect(samples + 2, samples[1], phase, 119)
               == chip_effect(samples, 0, phase + 2 * 65536, 119));
    }
    assert(chip_effect(samples, 0, 0, 120) == 0);
    assert(chip_effect(samples, 0, 32768, 120) == -64 * 60);
    assert(chip_effect(samples, 0, 65536, 120) == -128 * 60);
    assert(chip_effect(samples, 0, 2 * 65536, 120) == 127 * 60);
}

enum { peak_music = 18144, peak_effects = 8 * 128 * 127 };

static void check_effects_gain(void)
{
    // A sustained effect should settle below its attack level. Its
    // envelope must be independent of the fader and decay to silence.
    struct chip_mix_state quiet = {0}, loud = {0};
    int attack = 0;
    for (unsigned i = 0; i < 2048; ++i) {
        int input = i < 256 ? 4096 : 0;
        int a = chip_effects_mix(&quiet, i & 7, input, 5);
        int b = chip_effects_mix(&loud, i & 7, input, 15);
        assert(quiet.envelope == loud.envelope);
        if (i == 4) attack = b;
        if (i == 255) {
            assert(b > 0 && b < attack);
            assert(b >= 3 * a && b <= 3 * a + 256);
        }
        if (i >= 264) assert(!a && !b);
    }
    assert(!loud.envelope);

    // All eight channels can peak together. The envelope always reaches
    // at least half the instantaneous magnitude, bounding the drive.
    for (unsigned i = 0; i < 1024; ++i) {
        int input = (i & 4) ? peak_effects : -peak_effects;
        int drive = chip_effects_mix(&loud, i & 7, input, 25);
        assert(drive >= -2 * 25 * 5120 && drive <= 2 * 25 * 5120);
    }
}

static void check_speaker_levels(void)
{
    int32_t fx[512];
    // Compare a quiet tone at rate/8 (about 3.1 kHz) with a steady
    // input at the same amplitude. Both paths should boost the tone.
    for (int source = 0; source < 2; ++source) {
        struct chip_mix_state state = {0};
        for (int i = 0; i < 512; ++i) {
            int sample = (i < 64 || (i & 4)) ? 24 : -24;
            pcm[2*i] = pcm[2*i+1] = source ? 0 : sample;
            fx[i] = source ? sample : 0;
        }
        chip_mix(&state, pcm, fx, 512, 1, 5);
        int steady = pcm[2*63];
        if (source) assert(steady > 1100 && steady < 1200);
        else assert(steady == 429);
        int sum = 0;
        for (int i = 128; i < 512; ++i) {
            int sample = pcm[2*i];
            sum += sample < 0 ? -sample : sample;
            assert(sample > -18432 && sample < 18432);
        }
        // Keep the chiptune's brightness off the sampled effects.
        if (source) {
            assert(sum > (512 - 128) * 2 * steady);
            assert(sum < (512 - 128) * 3 * steady);
        } else assert(sum > (512 - 128) * 8 * steady);
    }
    struct chip_mix_state restored = {0};
    for (int i = 0; i < 64; ++i) pcm[2*i] = pcm[2*i+1] = 24;
    chip_mix(&restored, pcm, fx, 64, 2, 0);
    assert(pcm[2*63] == 573);

    // All channels reverse together. Check the step limit across a block
    // boundary and when both sliders go to zero with sound still playing.
    struct chip_mix_state state = {0};
    for (int i = 0; i < 512; ++i) {
        int sign = (i & 16) ? 1 : -1;
        pcm[2*i] = pcm[2*i+1] = sign * peak_music;
        fx[i] = sign * peak_effects;
    }
    chip_mix(&state, pcm, fx, 256, 10, 10);
    chip_mix(&state, pcm + 512, fx + 256, 240, 10, 10);
    chip_mix(&state, pcm + 992, fx + 496, 16, 0, 0);
    for (int i = 0; i < 512; ++i) {
        int sample = pcm[2*i];
        int step = sample - (i ? pcm[2*i-2] : 0);
        assert(sample >= -30720 && sample <= 30720);
        assert(step >= -15360 && step <= 15360);
        if (i >= 499) assert(sample == 0);
    }
}

static void check_output(void)
{
    // Even the largest mix of nine voices and eight effects is bounded.
    int prev = 0;
    // Sum the music EQ bound and the maximum compressed effect.
    const int max_drive = (3 + 4 * 16) * 17 * peak_music + 2 * 25 * 5120;
    for (int i = 0; i <= max_drive; i += i < 65536 ? 1 : 257) {
        int y = chip_limit(i);
        assert(y >= prev && y <= 30720 && chip_limit(-i) == -y);
        if (i <= 18432) assert(y == i);
        prev = y;
    }
    assert(chip_limit(max_drive) >= prev && chip_limit(max_drive) <= 30720);
    int32_t fx[512];
    int16_t split[1024];
    chord();
    chip_render(pcm, 512);
    memcpy(split, pcm, sizeof split);
    for (unsigned i = 0; i < 512; ++i)
        fx[i] = i % 23 ? (int)i * 21 - 6000 : 8 * 128 * 127;
    struct chip_mix_state a = {0}, b = {0};
    chip_mix(&a, pcm, fx, 512, 10, 10);
    chip_mix(&b, split, fx, 255, 10, 10);
    chip_mix(&b, NULL, NULL, 0, 0, 0);
    chip_mix(&b, split + 510, fx + 255, 257, 10, 10);
    assert(memcmp(split, pcm, sizeof split) == 0);
    for (int i = 0; i < 512; ++i)
        assert(pcm[2*i] == pcm[2*i+1] && pcm[2*i] <= 30720 && pcm[2*i] >= -30720);
    chip_mix(&a, pcm, fx, 512, 0, 0);
    for (int i = 64; i < 1024; ++i) assert(pcm[i] == 0);

    // At moderate levels each fader should be monotonic and independent.
    for (int source = 0; source < 2; ++source) {
        prev = -1;
        for (int vol = 0; vol <= 10; ++vol) {
            struct chip_mix_state state = {0};
            for (int i = 0; i < 64; ++i) {
                pcm[i*2] = pcm[i*2+1] = 200;
                fx[i] = 400;
            }
            chip_mix(&state, pcm, fx, 64, source ? 0 : vol, source ? vol : 0);
            assert(pcm[126] > prev);
            assert(vol || pcm[126] == 0);
            prev = pcm[126];
        }
    }
}

int main(void)
{
    expect_silence();
    check_pitch_and_gain();
    check_drums();
    check_split_buffers();
    check_wave_edges();
    check_effect_interpolation();
    check_effects_gain();
    check_speaker_levels();
    check_output();
    puts("Chiptune tests passed");
}
