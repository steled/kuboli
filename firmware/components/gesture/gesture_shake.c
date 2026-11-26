#include "gesture_shake.h"

#include <string.h>

void gesture_shake_init(gesture_shake_t *s, const gesture_shake_cfg_t *cfg)
{
    memset(s, 0, sizeof(*s));
    s->cfg = *cfg;
}

/* one sample; true if it was a new counted peak */
static bool peak(gesture_shake_t *s, uint32_t now_ms, uint32_t deviation_mg)
{
    /* unsigned subtraction keeps working across the 32-bit millisecond wrap */
    if (s->active && now_ms - s->last_peak_ms > s->cfg.quiet_ms) {
        s->active = false;
        s->reported = false;
        s->peaks = 0;
    }
    if (deviation_mg <= s->cfg.threshold_mg) {
        return false;
    }
    if (s->active && now_ms - s->last_peak_ms < s->cfg.peak_holdoff_ms) {
        return false;
    }
    s->active = true;
    s->last_peak_ms = now_ms;
    if (s->peaks < UINT8_MAX) {
        s->peaks++;
    }
    return true;
}

/* the burst's first report, once it has enough peaks */
static bool first_report(gesture_shake_t *s)
{
    if (s->reported || s->peaks < s->cfg.min_peaks) {
        return false;
    }
    s->reported = true;
    s->since_report = 0;
    return true;
}

bool gesture_shake_update(gesture_shake_t *s, uint32_t now_ms, uint32_t deviation_mg)
{
    return peak(s, now_ms, deviation_mg) && first_report(s);
}

bool gesture_shake_update_repeat(gesture_shake_t *s, uint32_t now_ms, uint32_t deviation_mg)
{
    if (!peak(s, now_ms, deviation_mg)) {
        return false;
    }
    if (!s->reported) {
        return first_report(s);
    }
    if (++s->since_report < s->cfg.min_peaks) {
        return false;
    }
    s->since_report = 0;
    return true;
}
