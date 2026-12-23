#include "video.h"
#include "demo_video.h"
#include "demo_column_cache.h"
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

static void test_column_cache(void)
{
    static demo_column_cache banks[2];
    /* row -1 wraps to row 127 on a wall. A masked column can have fewer
     * encoded rows than its patch height, and needs a defined edge pixel. */
    assert(demo_column_last(-1, 5, 128, true) == 127);
    assert(demo_column_last(-1, 5, 128, false) == 5);
    assert(demo_column_last(-1, 5, 127, true) == 5);
    assert(demo_column_last(0, 5, 128, true) == 5);
    assert(demo_column_last(0, 100, 64, true) == 63);
    uint8_t edge[128] = {9};
    edge[127] = 55;
    demo_column_pad(edge, 127, 128);
    assert(edge[127] == 55);
    demo_column_pad(edge, 5, 128);
    assert(edge[127] == 9);
    edge[127] = 44;
    demo_column_pad(edge, 126, 127);
    assert(edge[127] == 9);
    edge[63] = 80;
    demo_column_pad(edge, 63, 64);
    assert(edge[64] == 80 && edge[127] == 9);
    uint8_t *a, *b;
    assert(!demo_column_lookup(banks, 1, 0, 0, &a));
    a[0] = 42;
    assert(demo_column_lookup(banks, 1, 0, 0, &b) && b[0] == 42);
    /* An earlier frame only decoded part of this column. */
    assert(!demo_column_lookup(banks, 1, 0, 127, &a));
    for (unsigned i = 0; i < 128; ++i) a[i] = (uint8_t)(255 - i);
    assert(!demo_column_lookup(banks + 1, 1, 0, 127, &b));
    memset(b, 17, 128);
    for (unsigned i = 0; i < 128; ++i) {
        assert(demo_column_lookup(banks, 1, 0, i, &a) && a[i] == 255 - i);
        assert(demo_column_lookup(banks + 1, 1, 0, i, &b) && b[i] == 17);
    }
    /* Collisions on either key must never reuse another column's pixels. */
    assert(!demo_column_lookup(banks, 1, demo_column_slots, 10, &a));
    memset(a, 3, 11);
    assert(!demo_column_lookup(banks, 1 + demo_column_slots, demo_column_slots, 5, &a));
    memset(a, 4, 6);
    assert(!demo_column_lookup(banks, 1, 0, 0, &a));
    a[0] = 1;
    assert(demo_column_lookup(banks + 1, 1, 0, 127, &b) && b[127] == 17);
}

static void test_scene_clip(void)
{
    /* Include empty intervals and both edges of the 320-column viewport. */
    for (int first = 0; first <= 320; ++first) {
        unsigned leading = 0;
        unsigned visible = 0;
        for (int end = first; end <= 320; ++end) {
            int left = first, right = end;
            unsigned skipped = demo_clip_scene(&left, &right);
            assert(skipped == leading);
            assert(45 <= left && left <= right && right <= 275);
            assert((unsigned)(right - left) == visible);
            if (visible) assert(left - first == (int)skipped);
            if (end > first)
                assert(demo_wall_outside_scene(first, end - 1) == !visible);
            if (end < 45) ++leading;
            else if (end < 275) ++visible;
        }
    }
}

static void test_scene_expansion(void)
{
    _Alignas(4) uint8_t storage[320 + 8];
    for (unsigned offset = 1; offset <= 4; ++offset) {
        memset(storage, 0xa5, sizeof storage);
        uint8_t *row = storage + offset;
        for (unsigned x = 0; x < 320; ++x) row[x] = (uint8_t)x;
        demo_square_scene_row(row);
        for (unsigned x = 0; x < 240; ++x)
            assert(row[x * 4 / 3] == (uint8_t)(45 + (2 * x + 1) * 230 / 480));
        for (unsigned x = 3; x < 320; x += 4)
            assert(row[x] == row[x - 1]);
        assert(row[-1] == 0xa5 && row[320] == 0xa5);
    }
}

static void test_fast_scene_clip(void)
{
    for (int x = 0; x < 320; ++x) {
        bool visible = x >= 45 && x < 275;
        assert(demo_scene_column(x, false, true) == x);
        assert(demo_scene_column(x, true, false) == (visible ? x : -1));
        int expected = visible && (x & 1) ? (x - 45) / 2 : -1;
        assert(demo_scene_column(x, true, true) == expected);
    }
    // A wall or sprite can begin or end between samples, including a
    // one-column interval with no sample. Also exercise a reversed texture.
    for (int first = 0; first <= 320; ++first) {
        for (int end = first; end <= 320; ++end) {
            int left = first, right = end;
            unsigned skipped = demo_clip_samples(&left, &right, true);
            assert(left >= 45 && left <= right && right <= 275);
            unsigned step = (first & 1) ? 0x158a1u : 0u - 0x311fbu;
            unsigned frac = 0xfff1ffffu + step * skipped;
            int next = left;
            for (int x = first; x < end; ++x) {
                if (x < 45 || x >= 275 || !(x & 1)) continue;
                assert(next == x && next < right);
                assert(frac == 0xfff1ffffu + step * (unsigned)(x - first));
                next += 2;
                frac += 2 * step;
            }
            assert(next >= right);
        }
    }
}

static void test_fast_scene_spans(void)
{
    // Packed coordinates wrap and carry across the two texture axes.
    const uint32_t steps[] = {0, 1, 0x0001ffffu, 0x80238fffu, 0xffffffffu};
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; ++i) {
        uint32_t pos = 0xfffff000u, step = steps[i], full = pos;
        for (unsigned x = 0; x < 320; ++x, full += step) {
            assert(demo_span_start(pos, step, x, false) == full);
            int sample = demo_scene_column((int)x, true, true);
            if (sample < 0) continue;
            uint32_t fast = demo_span_start(pos, step, (unsigned)sample, true);
            assert(fast == full);
            assert(fast + 2u * step == full + step + step);
        }
    }
}

static void test_fast_scene_expansion(void)
{
    _Alignas(4) uint8_t storage[320 + 8];
    for (unsigned offset = 1; offset <= 4; ++offset) {
        uint8_t *row = storage + offset;
        for (unsigned y = 0; y < 168; ++y) {
            memset(storage, 0xa5, sizeof storage);
            for (unsigned k = 0; k < demo_fast_width; ++k)
                row[k] = (uint8_t)(45 + 2 * k + 17 * y);
            demo_fast_scene_row(row);
            for (unsigned x = 0; x < 240; ++x) {
                unsigned original = (2 * x + 1) * 230 / 480;
                unsigned expected = 45 + (original & ~1u);
                assert(row[x * 4 / 3] == (uint8_t)(expected + 17 * y));
            }
            for (unsigned x = 3; x < 320; x += 4)
                assert(row[x] == row[x - 1]);
            assert(row[-1] == 0xa5 && row[320] == 0xa5);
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
    test_column_cache();
    test_scene_clip();
    test_scene_expansion();
    test_fast_scene_clip();
    test_fast_scene_spans();
    test_fast_scene_expansion();
    test_solid_row_bounds();
    test_demo_view(false);
    test_demo_view(true);
    test_scaling();
    test_palette();
    puts("video tests passed");
}
