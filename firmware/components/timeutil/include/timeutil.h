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

#endif
