#include "libraries/bitmap_fonts/font8_data.hpp"
#include <cstdint>

// Rasterize one row in the menu's 320-column coordinate system. The reference
// patch supplies the cap height. Uppercase font8 glyphs occupy seven rows.
extern "C" void presto_label_row(uint16_t *line, int x, unsigned row, unsigned height,
                                 const char *text, const uint16_t *palette)
{
    uint16_t color = palette[176 + row * 8 / height];
    const unsigned bit = 1u << (row * 7 / height);
    for (; *text && x < 320; ++text) {
        unsigned glyph = static_cast<unsigned char>(*text) - 32u;
        if (glyph >= bitmap::base_chars) continue;
        unsigned columns = font8.widths[glyph];
        const uint8_t *pixels = font8.data + glyph * font8.max_width;
        int origin = x;
        for (unsigned c = 0; c < columns; ++c) {
            int end = origin + static_cast<int>(((c + 1) * height + 3) / 7);
            if (pixels[c] & bit)
                for (int px = x; px < end && px < 320; ++px) line[px] = color;
            x = end;
        }
        x += (height + 3) / 7;
    }
}
