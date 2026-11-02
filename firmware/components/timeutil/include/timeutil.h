#ifndef TIMEUTIL_H
#define TIMEUTIL_H

#include <stdint.h>

/* Proleptic Gregorian calendar <-> UTC seconds since 1970 (no time zones, no leap seconds).
 * Algorithm: H. Hinnant, "chrono-Compatible Low-Level Date Algorithms". */

typedef struct {
    int32_t year;
    uint8_t month; /* 1..12 */
    uint8_t day;   /* 1..31 */
    uint8_t hour, minute, second;
    uint8_t weekday; /* 0 = Sunday */
} timeutil_civil_t;

int64_t timeutil_to_utc(const timeutil_civil_t *c);
timeutil_civil_t timeutil_from_utc(int64_t utc);

/* Central European time incl. summer time: 60 (CET) or 120 (CEST) minutes ahead of UTC.
 * Summer time runs from the last Sunday in March 02:00 CET to the last Sunday in October
 * 03:00 CEST, i.e. both switches at 01:00 UTC (SoZV § 2, Directive 2000/84/EC). */
int16_t timeutil_cet_offset_min(int64_t utc);

/* Easter Sunday of a Gregorian year (Western churches; the "anonymous Gregorian algorithm"). */
void timeutil_easter(int32_t year, uint8_t *month, uint8_t *day);

#endif
