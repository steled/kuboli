#ifndef GESTURE_SHAKE_H
#define GESTURE_SHAKE_H

#include <stdbool.h>
#include <stdint.h>

/* Hardware-independent shake detector. A "shake" is a burst of at least min_peaks
 * acceleration peaks (|a| deviating from 1 g by more than threshold_mg), peaks at least
 * peak_holdoff_ms apart; a burst ends after quiet_ms without a peak. One event per burst.
 * Tuned with recordings from the board, see docs/hardware.md. */

typedef struct {
    uint16_t threshold_mg;
    uint16_t peak_holdoff_ms;
    uint16_t quiet_ms;
    uint8_t min_peaks;
} gesture_shake_cfg_t;

typedef struct {
    gesture_shake_cfg_t cfg;
    uint32_t last_peak_ms;
    uint8_t peaks;
    bool active;
    bool reported;
    uint8_t since_report; /* peaks after the last report (gesture_shake_update_repeat) */
} gesture_shake_t;

#define GESTURE_SHAKE_DEFAULT_CFG                                                                  \
    {.threshold_mg = 600, .peak_holdoff_ms = 300, .quiet_ms = 2000, .min_peaks = 3}

void gesture_shake_init(gesture_shake_t *s, const gesture_shake_cfg_t *cfg);

/* Feed one sample: now_ms (monotonic), deviation_mg = | |a| - 1000 mg |.
 * Returns true exactly once per detected shake. */
bool gesture_shake_update(gesture_shake_t *s, uint32_t now_ms, uint32_t deviation_mg);

/* The same, but a burst that goes on reports again after every min_peaks further peaks (the silly
 * mode, ADR 0027: a new face while the child keeps shaking). */
bool gesture_shake_update_repeat(gesture_shake_t *s, uint32_t now_ms, uint32_t deviation_mg);

#endif
