#ifndef MEASURE_H
#define MEASURE_H

/* Power measurement with a USB meter in the cable (phase 8, docs/power.md, 2026-10-29): charging
 * off, then fixed states of MEASURE_STEP_S each, then everything as before. Started by the USB
 * command MEASURE; the meter is read on the PC (tools/tc66c-log.py). */
#define MEASURE_STEP_S 60
#define MEASURE_LEAD_S 20 /* before the first step: the PC starts logging, charging stops */

void measure_start(void);

#endif
