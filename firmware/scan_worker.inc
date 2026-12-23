// SPDX-License-Identifier: GPL-2.0-or-later
// Scan-position scheduling adapted from vwillcox/presto-doom at f3327224.
// A release publishes the immutable scene and overlay list. Only the worker
// consumes these, and it releases the buffers before the next presentation.
#include "scan_window.h"
#if PRESTO_SCAN_SYNC
extern uint32_t presto_panel_scan_rows(void);
#else
// The diagnostic drivers have no row-address DMA. They compose synchronously.
static inline uint32_t presto_panel_scan_rows(void) { return 0; }
#endif
static uint32_t risks;
static struct {
    uint32_t origin;
    unsigned next;
    bool pending, late;
} scan_job;

unsigned presto_scan_risks(void) {
    return __atomic_load_n(&risks, __ATOMIC_RELAXED);
}

static void count_risk(void) {
    // The producer waits for the previous job before writing any rows.
    __atomic_store_n(&risks, presto_scan_risks() + 1u, __ATOMIC_RELAXED);
}

void presto_wait_rows(void) {
    while (__atomic_load_n(&scan_job.pending, __ATOMIC_ACQUIRE)) {
        I_UpdateSound();
        if (__atomic_load_n(&scan_job.pending, __ATOMIC_ACQUIRE)) __wfe();
    }
}

// Process at most eight rows at a time. Return to the renderer promptly
// when a new job arrives, even with a full frame ready for conversion.
bool presto_scan_step(void) {
    static uint32_t line[SCREENWIDTH / 2];
    if (!__atomic_load_n(&scan_job.pending, __ATOMIC_ACQUIRE)) return false;
    uint32_t progress = presto_panel_scan_rows();
    unsigned first = scan_job.next;
    if (!first) scan_job.origin = scan_origin(progress);
    uint16_t *panel = presto_panel_pixels();
    while (scan_job.next < SCREENHEIGHT && scan_job.next - first < 8) {
        unsigned y = scan_job.next;
        unsigned bottom = demo_row_start(y + 1, true);
        if (!scan_can_write(scan_job.origin, progress, bottom)) break;
        // As soon as an overlay ends, go back to direct conversion. Keep
        // the final scene row as the compositor's basis for the status bar.
        if (y + 1 < MAIN_VIEWHEIGHT && !vpatchlists->vpatch_next[0] &&
            !vpatchlists->vpatch_starters[y]) {
            demo_present_indexed_row(panel, y, frame_buffer[display_frame_index] + y * SCREENWIDTH, palette);
        } else {
            compose_scanline(line, y);
            demo_scale_row(panel, y, (const uint16_t *)line, true);
        }
        progress = presto_panel_scan_rows();
        unsigned top = demo_row_start(y, true);
        if (bottom != top && scan_deadline_passed(scan_job.origin, progress, top))
            scan_job.late = true;
        ++scan_job.next;
    }
    if (scan_job.next == SCREENHEIGHT) {
        if (scan_job.late) count_risk();
        __atomic_store_n(&scan_job.pending, false, __ATOMIC_RELEASE);
        __sev();
        return true;
    }
    return scan_job.next != first;
}
