/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef PRESTO_CHIPTUNE_H
#define PRESTO_CHIPTUNE_H

#include <stdint.h>

enum { chip_rate = 24858, chip_voices = 9 };

/* The existing music sequencer owns the clock and allocates the voices.
 * Keep a single synth instance, just like the onboard OPL driver. */
void chip_reset(void);
void chip_instrument(unsigned voice, unsigned program, unsigned percussion_key);
void chip_write(unsigned reg, unsigned value);
void chip_render(int16_t *stereo, unsigned count);

#endif
