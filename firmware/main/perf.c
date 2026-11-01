#include "perf.h"

#include "board_display.h"
#include "esp_timer.h"

static perf_t s_perf;
static int64_t s_since, s_refr_start, s_flush_start;
static uint64_t s_frame_px;

/* runs in the LVGL task */
static void display_cb(lv_event_t *e)
{
    const int64_t now = esp_timer_get_time();
    switch (lv_event_get_code(e)) {
    case LV_EVENT_REFR_START:
        s_refr_start = now;
        s_frame_px = 0;
        break;
    case LV_EVENT_FLUSH_START: {
        const lv_area_t *a = lv_event_get_param(e);
        s_frame_px += (uint64_t)lv_area_get_size(a);
        s_flush_start = now;
        break;
    }
    case LV_EVENT_FLUSH_FINISH:
        s_perf.flush_us += (uint64_t)(now - s_flush_start);
        break;
    case LV_EVENT_REFR_READY:
        if (s_frame_px) { /* a refresh with nothing to draw is no frame */
            const uint32_t us = (uint32_t)(now - s_refr_start);
            s_perf.frames++;
            s_perf.px += s_frame_px;
            s_perf.refr_us += us;
            if (us > s_perf.max_refr_us) {
                s_perf.max_refr_us = us;
            }
        }
        break;
    default:
        break;
    }
}

void perf_attach(lv_display_t *disp)
{
    s_since = esp_timer_get_time();
    lv_display_add_event_cb(disp, display_cb, LV_EVENT_ALL, NULL);
}

bool perf_read(perf_t *out, bool reset)
{
    if (!board_display_lock(1000)) {
        return false;
    }
    const int64_t now = esp_timer_get_time();
    *out = s_perf;
    out->elapsed_us = now - s_since;
    if (reset) {
        s_perf = (perf_t){0};
        s_since = now;
    }
    board_display_unlock();
    return true;
}
