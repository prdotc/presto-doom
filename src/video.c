#include "video.h"

#include <stddef.h>
#include <string.h>

void video_scale_row(const uint8_t *source, uint8_t *destination)
{
    for (unsigned x = 0; x < VIDEO_SOURCE_WIDTH; x += 2) {
        unsigned target = x + x / 2;
        destination[target] = source[x];
        destination[target + 1] = source[x];
        destination[target + 2] = source[x + 1];
    }
}

void video_scale_indexed(const uint8_t *source, uint8_t *destination)
{
    unsigned source_row = 0;
    unsigned phase = 0;
    const uint8_t *previous = NULL;

    for (unsigned y = 0; y < VIDEO_VIEW_HEIGHT; ++y) {
        const uint8_t *row = source + source_row * VIDEO_SOURCE_WIDTH;
        if (row == previous) {
            memcpy(destination, destination - VIDEO_PANEL_WIDTH, VIDEO_PANEL_WIDTH);
        } else {
            video_scale_row(row, destination);
            previous = row;
        }
        destination += VIDEO_PANEL_WIDTH;
        phase += VIDEO_SOURCE_HEIGHT;
        if (phase >= VIDEO_VIEW_HEIGHT) {
            phase -= VIDEO_VIEW_HEIGHT;
            ++source_row;
        }
    }
}

void video_panel_palette(const uint8_t *rgb, uint32_t *panel)
{
    for (unsigned i = 0; i < VIDEO_PALETTE_SIZE; ++i) {
        uint32_t red = rgb[3 * i] >> 2;
        uint32_t green = rgb[3 * i + 1] >> 2;
        uint32_t blue = rgb[3 * i + 2] >> 2;
        panel[i] = ((red >> 1) << 27) | (green << 21) | (blue << 15)
                 | ((red & 1u) << 14);
    }
}
