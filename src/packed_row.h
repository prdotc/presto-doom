#ifndef PRESTO_PACKED_ROW_H
#define PRESTO_PACKED_ROW_H

#include <stdint.h>

/* WHX solid patches store the left pixel in the low nibble. */
static inline const uint8_t *decode_solid_row(uint16_t *dest, const uint8_t *data,
                                             unsigned width, const uint16_t *palette)
{
    for (unsigned pair = 0; pair < width / 2; ++pair) {
        uint8_t indices = *data++;
        *dest++ = palette[indices & 15];
        *dest++ = palette[indices >> 4];
    }
    if (width & 1) *dest = palette[*data++ & 15];
    return data;
}

#endif
