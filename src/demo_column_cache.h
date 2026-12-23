#ifndef PRESTO_DEMO_COLUMN_CACHE_H
#define PRESTO_DEMO_COLUMN_CACHE_H

#include <stdbool.h>
#include <stdint.h>

/* The embedded data is immutable until reset. Cache palette indices before
 * lighting, so a change in brightness never invalidates a decoded column.
 * Each core owns one bank. A collision only causes a fresh decode. */
enum { demo_column_slots = 192, demo_column_height = 128 };

typedef struct {
    uint16_t patch, column;
    uint8_t last;  /* Inclusive end of the decoded prefix. */
    uint8_t pixels[demo_column_height];
} demo_column;

typedef struct {
    demo_column entries[demo_column_slots];
} demo_column_cache;

/* The renderer addresses rows modulo 128. A negative start can sample
 * row 127 even if the bottom of the visible run is close to row zero.
 * Masked patches store only their opaque runs, so don't extend a short
 * masked prefix just to read that pixel. */
static inline int demo_column_last(int start, int end, int height, bool opaque)
{
    if (start < 0 && opaque && (start < -1 || height >= demo_column_height))
        end = demo_column_height - 1;
    if (end < 0) end = 0;
    return end < height ? end : height - 1;
}

static inline void demo_column_pad(uint8_t *pixels, int last, int height)
{
    if (last < demo_column_height - 1) pixels[demo_column_height - 1] = pixels[0];
    if (height < demo_column_height - 1 && last == height - 1)
        pixels[height] = pixels[last];
}

/* Call only for positive patch numbers. Zero marks an unused entry. The
 * caller fills pixels[0..last] on a miss before looking up another column. */
static inline bool demo_column_lookup(demo_column_cache *bank, uint16_t patch,
                                      uint16_t column, uint8_t last, uint8_t **pixels)
{
    unsigned index = (column + patch * 67u) % demo_column_slots;
    demo_column *entry = &bank->entries[index];
    *pixels = entry->pixels;
    if (entry->patch == patch && entry->column == column && entry->last >= last)
        return true;
    entry->patch = patch;
    entry->column = column;
    entry->last = last;
    return false;
}

#endif
