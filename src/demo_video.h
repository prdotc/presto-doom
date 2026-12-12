#ifndef PRESTO_DEMO_VIDEO_H
#define PRESTO_DEMO_VIDEO_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { demo_scene_left = 45, demo_scene_width = 230 };

/* Wall ranges include both endpoints. Keep partially visible ranges intact
 * so texture interpolation uses the same endpoints as the full view. */
static inline bool demo_wall_outside_scene(int first, int last)
{
    return last < demo_scene_left || first >= demo_scene_left + demo_scene_width;
}

/* Expand the center 230 scene pixels in place before DOOM draws its UI.
 * The panel scaler later takes the first three pixels of each four.
 * Work toward the center so unread pixels survive the expansion. */
static inline void demo_expand_triplet(uint8_t *dest, const uint8_t *src)
{
    uint8_t a = src[0], b = src[1], c = src[2];
    dest[0] = a;
    dest[1] = b;
    dest[2] = dest[3] = c;
}

static inline void demo_square_scene_row(uint8_t *row)
{
    /* Each block consumes 23 source pixels and fills 32 framebuffer bytes.
     * The five left blocks expand forward and the five right blocks backward.
     * Keep each source triplet in registers before writing overlapping bytes. */
    for (unsigned block = 0; block < 5; ++block) {
        uint8_t *dest = row + block * 32;
        const uint8_t *src = row + demo_scene_left + block * 23;
        for (unsigned group = 0; group < 8; ++group)
            demo_expand_triplet(dest + group * 4, src + (group * 23 + 3) / 8);
    }
    for (unsigned block = 10; block-- > 5;) {
        uint8_t *dest = row + block * 32;
        const uint8_t *src = row + demo_scene_left + block * 23;
        for (unsigned group = 8; group-- > 0;)
            demo_expand_triplet(dest + group * 4, src + (group * 23 + 3) / 8);
    }
}

/* A classic 320 x 200 menu occupies 240 x 180 logical panel pixels. */
static inline unsigned demo_menu_row(unsigned y)
{
    return 30 + (9 * y + 5) / 10;
}

static inline unsigned demo_menu_column(unsigned source_x)
{
    return (3 * source_x + 3) / 4;
}

/* Compose into a 240-square RGB565 buffer. ST7701 doubles both dimensions. */
/* First destination row sampling this source row. A 320 x 32 status bar
 * scaled to 240 wide needs 32 * 0.75 * 1.2 = 28.8 logical rows. */
static inline unsigned demo_row_start(unsigned y, bool has_status_bar)
{
    if (!has_status_bar) return (y * 6 + 4) / 5;
    if (y < 168) return (y * 211 + 83) / 168;
    return 211 + ((y - 168) * 29 + 15) / 32;
}

static inline void demo_pack_row(uint16_t *dest, const uint16_t *source)
{
    for (unsigned x = 0; x < 320; x += 4) {
        *dest++ = source[x];
        *dest++ = source[x + 1];
        *dest++ = source[x + 2];
    }
}

/* Direct path for scene rows with no RGB overlays. The indexed framebuffer
 * already contains the square-view crop and any HUD text drawn into it. */
static inline void demo_present_indexed_row(uint16_t *panel, unsigned y,
                                           const uint8_t *row, const uint16_t *palette)
{
    unsigned start = demo_row_start(y, true);
    uint16_t *dest = panel + start * 240;
    for (unsigned x = 0; x < 320; x += 4) {
        *dest++ = palette[row[x]];
        *dest++ = palette[row[x + 1]];
        *dest++ = palette[row[x + 2]];
    }
    if (demo_row_start(y + 1, true) == start + 2)
        memcpy(dest, dest - 240, 240 * sizeof(*dest));
}

static inline void demo_scale_row(uint16_t *panel, unsigned y, const uint16_t *source, bool has_status_bar)
{
    unsigned target = demo_row_start(y, has_status_bar);
    unsigned end = demo_row_start(y + 1, has_status_bar);
    if (target == end) return;
    uint16_t *start = panel + target * 240;
    uint16_t *dest = start;
    demo_pack_row(dest, source);
    dest += 240;
    if (end - target == 2) memcpy(dest, start, 240 * sizeof(*start));
}
#endif
