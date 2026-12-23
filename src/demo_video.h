#ifndef PRESTO_DEMO_VIDEO_H
#define PRESTO_DEMO_VIDEO_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef PRESTO_FAST_VIEW
#define PRESTO_FAST_VIEW 0
#endif

enum {
    demo_scene_left = 45,
    demo_scene_width = 230,
    demo_fast_width = demo_scene_width / 2
};

/* Wall ranges include both endpoints. Keep partially visible ranges intact
 * so texture interpolation uses the same endpoints as the full view. */
static inline bool demo_wall_outside_scene(int first, int last)
{
    return last < demo_scene_left || first >= demo_scene_left + demo_scene_width;
}

/* Clip [first, end) after setting up texture interpolation. Advance its phase
 * by the returned number of input columns discarded from the left. */
static inline unsigned demo_clip_scene(int *first, int *end)
{
    const int right = demo_scene_left + demo_scene_width;
    if (*end <= demo_scene_left) {
        unsigned skipped = (unsigned)*end - (unsigned)*first;
        *first = *end = demo_scene_left;
        return skipped;
    }
    if (*first >= right) {
        *first = *end = right;
        return 0;
    }
    if (*end > right) *end = right;
    if (*first >= demo_scene_left) return 0;
    unsigned skipped = (unsigned)demo_scene_left - (unsigned)*first;
    *first = demo_scene_left;
    return skipped;
}

/* Keep the same sampling grid across all adjacent walls, sprites and gaps.
 * Geometry and occlusion still use the original projected coordinates. */
static inline unsigned demo_clip_samples(int *first, int *end, bool fast)
{
    unsigned skipped = demo_clip_scene(first, end);
    if (fast && *first < *end && ((*first - demo_scene_left) & 1)) {
        ++*first;
        ++skipped;
    }
    return skipped;
}

/* Pack only after clipping. The flat renderer can then process each span
 * contiguously, stepping twice as far through the original texture. */
static inline int demo_scene_column(int x, bool cropped, bool fast)
{
    if (!cropped) return x;
    unsigned offset = (unsigned)x - demo_scene_left;
    if (offset >= demo_scene_width || (fast && (offset & 1))) return -1;
    return fast ? (int)(offset / 2) : x;
}

/* A floor or ceiling span has one combined, wrapping texture accumulator.
 * Apply the stride to its packed step so carries match the original span. */
static inline uint32_t demo_span_start(uint32_t position, uint32_t step,
                                       unsigned column, bool fast)
{
    unsigned x = fast ? demo_scene_left + 2 * column : column;
    return position + step * x;
}

/* Expand 115 samples to the usual 320-byte background before drawing UI.
 * One block of 23 samples covers 48 visible pixels in 16 groups of three.
 * The panel drops each fourth byte. Traverse right to left to allow overlap. */
static inline void demo_fast_scene_row(uint8_t *row)
{
    for (int block = 4; block >= 0; --block) {
        const uint8_t *src = row + block * 23;
        uint8_t *dest = row + block * 64;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 16
#endif
        for (int g = 15; g >= 0; --g) {
            uint8_t a = src[(6 * g + 1) * 23 / 96];
            uint8_t b = src[(6 * g + 3) * 23 / 96];
            uint8_t c = src[(6 * g + 5) * 23 / 96];
            uint8_t word[4] = {a, b, c, c};
            memcpy(dest + g * 4, word, sizeof word);
        }
    }
}

/* Expand the center 230 scene pixels in place before DOOM draws its UI.
 * The panel scaler later takes the first three pixels of each four.
 * Work toward the center so unread pixels survive the expansion. */
static inline void demo_expand_triplet(uint8_t *dest, const uint8_t *src)
{
    /* A word load captures the triplet before any overlapping store.
     * The extra byte read is at most column 275 of the 320-byte row. */
    uint32_t packed;
    memcpy(&packed, src, sizeof packed);
    unsigned char *bytes = (unsigned char *)&packed;
    bytes[3] = bytes[2];
    memcpy(dest, &packed, sizeof packed);
}

static inline void demo_square_scene_row(uint8_t *row)
{
    /* Each block consumes 23 source pixels and fills 32 framebuffer bytes.
     * Mirror the source triplets and destination words about the row center. */
    for (unsigned block = 0; block < 5; ++block) {
        for (unsigned group = 0; group < 8; ++group) {
            unsigned dx = block * 32 + group * 4;
            unsigned sx = demo_scene_left + block * 23 + (group * 23 + 3) / 8;
            demo_expand_triplet(row + dx, row + sx);
            demo_expand_triplet(row + (320 - 4 - dx), row + (320 - 3 - sx));
        }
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
