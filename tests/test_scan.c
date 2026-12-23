// SPDX-License-Identifier: GPL-2.0-or-later
// Exercise the actual worker with a deterministic display-row DMA simulator.
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "demo_video.h"
enum { SCREENHEIGHT = 200, MAIN_VIEWHEIGHT = 168, SCREENWIDTH = 320 };
static uint32_t completed;
static uint16_t pixels[240 * 240], reference[240 * 240], palette[256];
static uint8_t frame_buffer[2][320 * 168];
static unsigned display_frame_index;
static struct {
    unsigned vpatch_starters[SCREENHEIGHT], vpatch_next[1];
} list, *vpatchlists = &list;
static uint32_t fake_scan(void) { return completed; }
static uint16_t *presto_panel_pixels(void) { return pixels; }
static void I_UpdateSound(void) {}
static void __wfe(void) { assert(0); }
static void __sev(void) {}
static void compose_scanline(uint32_t *words, int y) {
    uint16_t *line = (uint16_t *)words;
    for (unsigned x = 0; x < SCREENWIDTH; ++x)
        line[x] = y >= MAIN_VIEWHEIGHT ? 0x2000 + y :
            palette[frame_buffer[display_frame_index][y * SCREENWIDTH + x]];
    if (y >= 0 && y < 6) line[10]=0x413;
    vpatchlists->vpatch_next[0] = y < 5;
}
uint32_t presto_panel_scan_rows(void) { return fake_scan(); }
#define PRESTO_SCAN_SYNC 1
#include "scan_worker.inc"
static void begin(unsigned position) {
    completed=position;
    memset(pixels,0,sizeof pixels);
    vpatchlists->vpatch_next[0]=0;
    vpatchlists->vpatch_starters[0]=1;
    scan_job.pending=true;
    scan_job.next=0;
    scan_job.late=false;
}
int main(void) {
    for(unsigned i=0;i<256;i++) palette[i] = 1 + i;
    for(unsigned i=0;i<320*168;i++) frame_buffer[0][i]=(uint8_t)(i*19u);
    uint32_t scratch[160];
    for(unsigned y=0;y<200;y++) {
        compose_scanline(scratch,y);
        demo_scale_row(reference,y,(uint16_t *)scratch,true);
    }
    for(unsigned phase=0;phase<480;phase++) {
        begin(480+phase);
        while(scan_job.pending) {
            assert(completed < 1440 + phase);
            unsigned before=scan_job.next;
            presto_scan_step();
            assert(scan_job.next - before <= 8);
            unsigned touched=demo_row_start(scan_job.next,true);
            assert(touched*2<=completed-480);
            if(touched<240) assert(!pixels[touched*240]);
            if(scan_job.pending) completed += (phase%7)+1;
        }
        presto_wait_rows();
        assert(!memcmp(pixels,reference,sizeof pixels));
        assert(!presto_scan_risks());
        assert(!presto_scan_step());
    }
    // Hold the worker through a full refresh. Count exactly one missed
    // deadline even when the scan overtakes an entire batch of rows.
    begin(120);
    assert(presto_scan_step());
    completed+=480;
    while(scan_job.pending) assert(presto_scan_step());
    assert(presto_scan_risks()==1);
    assert(!memcmp(pixels,reference,sizeof pixels));
    const uint32_t near_wrap=UINT32_MAX-44;
    assert(!scan_can_write(near_wrap,near_wrap+479u,240));
    assert(scan_can_write(near_wrap,near_wrap+480u,240));
    assert(!scan_deadline_passed(near_wrap,near_wrap+479u,0));
    assert(scan_deadline_passed(near_wrap,near_wrap+480u,0));
    puts("480 scan phases matched; delayed frame flagged once; wrap checks passed");
}
