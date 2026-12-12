#include <cstdint>
#include "presto_menu_font.h"

extern "C" void presto_label_row(uint16_t *line, int x, unsigned row, unsigned height,
                                 const char *text, const uint16_t *palette)
{
    unsigned sy = row * glyph_height / height;
    // M_SVOL in the pinned game data is 168 logical pixels wide.
    unsigned fraction = reference_advance / 2;
    for (; *text && x < 320; ++text) {
        unsigned glyph = static_cast<unsigned char>(*text) - first_char;
        if (glyph >= sizeof(widths)) continue;
        unsigned width = widths[glyph];
        for (unsigned dx = 0; dx < width && x < 320; ++dx) {
            unsigned index = sy * width + dx;
            unsigned pair = pixels[offsets[glyph] + index / 2];
            unsigned shade = index & 1 ? pair & 15 : pair >> 4;
            fraction += 168;
            while (fraction >= reference_advance) {
                if (shade && x < 320) line[x] = palette[shade == 1 ? 191 : 191 - shade];
                ++x;
                fraction -= reference_advance;
            }
        }
    }
}
