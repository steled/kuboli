#ifndef PERF_H
#define PERF_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

/* Drawing on the board (board self-test part 3, ADR 0019 step 9): counts LVGL's refreshes from
 * its display events. Developer build only. */
typedef struct {
    uint32_t frames;      /* refreshes that sent something to the panel */
    uint64_t px;          /* pixels sent */
    uint64_t refr_us;     /* time in those refreshes: drawing plus waiting for the transfer */
    uint64_t flush_us;    /* of that, handing to the panel: the port blocks there while the
                           * previous transfer runs (LVGL's own wait stayed near 0) */
    uint32_t max_refr_us; /* the longest refresh */
    int64_t elapsed_us;   /* since the last reset */
} perf_t;

/* Call once after the display is set up, under the display lock. */
void perf_attach(lv_display_t *disp);
/* The counts so far; reset: start again from now. Takes the display lock (not from the LVGL
 * task); false if it was busy. */
bool perf_read(perf_t *out, bool reset);

#endif
