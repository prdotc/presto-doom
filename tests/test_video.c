#include "video.h"
#include "demo_video.h"
#include "packed_row.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t source[VIDEO_SOURCE_WIDTH * VIDEO_SOURCE_HEIGHT];
static uint8_t guarded[2 + VIDEO_PANEL_WIDTH * VIDEO_VIEW_HEIGHT];

static void test_scaling(void)
{
    memset(guarded, 0xa5, sizeof guarded);
    for (unsigned y = 0; y < VIDEO_SOURCE_HEIGHT; ++y) {
        for (unsigned x = 0; x < VIDEO_SOURCE_WIDTH; ++x) {
            source[y * VIDEO_SOURCE_WIDTH + x] = (uint8_t)(x * 11 + y * 37);
        }
    }

    video_scale_indexed(source, guarded + 1);
    for (unsigned y = 0; y < VIDEO_VIEW_HEIGHT; ++y) {
        for (unsigned x = 0; x < VIDEO_PANEL_WIDTH; ++x) {
            unsigned sy = y * VIDEO_SOURCE_HEIGHT / VIDEO_VIEW_HEIGHT;
            unsigned sx = x * VIDEO_SOURCE_WIDTH / VIDEO_PANEL_WIDTH;
            assert(guarded[1 + y * VIDEO_PANEL_WIDTH + x] ==
                   source[sy * VIDEO_SOURCE_WIDTH + sx]);
        }
    }
    assert(guarded[0] == 0xa5);
    assert(guarded[sizeof guarded - 1] == 0xa5);
    assert(VIDEO_PANEL_WIDTH * 3 == VIDEO_VIEW_HEIGHT * 4);
    assert(VIDEO_VIEW_HEIGHT + 2 * VIDEO_TOP_BAR == VIDEO_PANEL_HEIGHT);
}

static void test_palette(void)
{
    static const uint8_t colors[VIDEO_PALETTE_SIZE * 3] = {
        [3] = 255, [7] = 255, [11] = 255,
        [12] = 255, [13] = 255, [14] = 255,
        [765] = 7, [766] = 3, [767] = 7
    };
    uint32_t output[VIDEO_PALETTE_SIZE];

    video_panel_palette(colors, output);
    assert(output[0] == 0);
    assert(output[1] == 0xf8004000u);
    assert(output[2] == 0x07e00000u);
    assert(output[3] == 0x001f8000u);
    assert(output[4] == 0xffffc000u);
    assert(output[255] == 0x0000c000u);
}

static void test_demo_view(bool has_status_bar)
{
    static uint16_t panel[240 * 240];
    uint16_t row[320];
    for (unsigned y = 0; y < 200; ++y) {
        for (unsigned x = 0; x < 320; ++x) row[x] = (uint16_t)(1 + 320 * y + x);
        demo_scale_row(panel, y, row, has_status_bar);
    }
    for (unsigned y = 0; y < 240; ++y) {
        for (unsigned x = 0; x < 240; ++x) {
            unsigned sy = y * 200 / 240;
            if (has_status_bar) {
                sy = y < 211 ? (2 * y + 1) * 168 / 422
                             : 168 + (2 * (y - 211) + 1) * 32 / 58;
            }
            unsigned expected = 1 + sy * 320 + x * 320 / 240;
            assert(panel[y * 240 + x] == expected);
        }
    }
}

static void test_solid_row_bounds(void)
{
    uint8_t packed[161];
    uint16_t palette[16];
    uint16_t guarded[322];
    for (unsigned i = 0; i < sizeof packed; ++i) packed[i] = (uint8_t)(i * 29);
    for (unsigned i = 0; i < 16; ++i) palette[i] = (uint16_t)(0x6200u + i);
    for (unsigned width = 0; width <= 320; ++width) {
        memset(guarded, 0xa5, sizeof guarded);
        const uint8_t *end = decode_solid_row(guarded + 1, packed, width, palette);
        assert(end == packed + (width + 1) / 2);
        assert(guarded[0] == 0xa5a5);
        assert(guarded[width + 1] == 0xa5a5);
        for (unsigned x = 0; x < width; ++x) {
            unsigned index = (packed[x / 2] >> (4 * (x % 2))) & 15;
            assert(guarded[x + 1] == palette[index]);
        }
    }
}

int main(void)
{
    // Every selected menu pixel has an owner, inside the centered 4:3 area.
    assert(demo_menu_row(0) == 30 && demo_menu_row(200) == 210);
    assert(demo_menu_column(0) == 0 && demo_menu_column(320) == 240);
    for (unsigned y = 0; y < 200; ++y)
        for (unsigned dy = demo_menu_row(y); dy < demo_menu_row(y + 1); ++dy)
            assert(((dy - 30) * 10 + 4) / 9 == y);
    for (unsigned x = 0; x < 320; ++x)
        for (unsigned dx = demo_menu_column(x); dx < demo_menu_column(x + 1); ++dx)
            assert(dx * 4 / 3 == x);
    static uint16_t direct[240 * 240], reference[240 * 240];
    uint16_t colors[256], expanded[320];
    uint8_t indices[320];
    for (unsigned i = 0; i < 256; ++i) colors[i] = (uint16_t)(i * 251);
    for (unsigned y = 0; y < 168; ++y) {
        for (unsigned x = 0; x < 320; ++x) {
            indices[x] = (uint8_t)(17 * x + y);
            expanded[x] = colors[indices[x]];
        }
        demo_scale_row(reference, y, expanded, true);
        demo_present_indexed_row(direct, y, indices, colors);
    }
    assert(memcmp(reference, direct, sizeof direct) == 0);
    for (int first = 0; first < 320; ++first) {
        bool visible = false;
        for (int last = first; last < 320; ++last) {
            visible |= last >= 45 && last <= 274;
            assert(demo_wall_outside_scene(first, last) == !visible);
        }
    }
    test_solid_row_bounds();
    uint8_t scene[322] = {0};
    for (unsigned x = 0; x < 320; ++x) scene[1 + x] = (uint8_t)x;
    demo_square_scene_row(scene + 1);
    for (unsigned x = 0; x < 240; ++x)
        assert(scene[1 + x * 4 / 3] == (uint8_t)(45 + (2 * x + 1) * 230 / 480));
    assert(!scene[0] && !scene[321]);
    test_demo_view(false);
    test_demo_view(true);
    test_scaling();
    test_palette();
    puts("video tests passed");
}
