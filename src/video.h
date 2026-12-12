#ifndef PRESTO_VIDEO_H
#define PRESTO_VIDEO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    VIDEO_SOURCE_WIDTH = 320,
    VIDEO_SOURCE_HEIGHT = 200,
    VIDEO_PANEL_WIDTH = 480,
    VIDEO_PANEL_HEIGHT = 480,
    VIDEO_VIEW_HEIGHT = 360,
    VIDEO_TOP_BAR = (VIDEO_PANEL_HEIGHT - VIDEO_VIEW_HEIGHT) / 2,
    VIDEO_PALETTE_SIZE = 256
};

/* Buffers must be distinct. Destination is exactly 480 x 360 indices.
 * The caller supplies black scanlines for the top and bottom bars. */
void video_scale_indexed(const uint8_t *source, uint8_t *destination);

/* Expand one 320-index row into 480 indices, with distinct buffers. */
void video_scale_row(const uint8_t *source, uint8_t *destination);

/* Encode 256 RGB triples for Pimoroni ST7701 indexed PIO scanout. */
void video_panel_palette(const uint8_t *rgb, uint32_t *panel);

#ifdef __cplusplus
}
#endif

#endif
