#include "timeutil.h"

#include <stdbool.h>

static int64_t floor_div(int64_t a, int64_t b)
{
    return a / b - ((a % b != 0) && ((a < 0) != (b < 0)));
}

static int64_t days_from_civil(int64_t y, unsigned m, unsigned d)
{
    y -= m <= 2;
    const int64_t era = floor_div(y, 400);
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

int64_t timeutil_to_utc(const timeutil_civil_t *c)
{
    return days_from_civil(c->year, c->month, c->day) * 86400 + c->hour * 3600 + c->minute * 60 +
           c->second;
}

timeutil_civil_t timeutil_from_utc(int64_t utc)
{
    timeutil_civil_t c;
    const int64_t days = floor_div(utc, 86400);
    const int64_t sod = utc - days * 86400;
    c.hour = (uint8_t)(sod / 3600);
    c.minute = (uint8_t)(sod / 60 % 60);
    c.second = (uint8_t)(sod % 60);
    const int64_t z = days + 719468;
    const int64_t era = floor_div(z, 146097);
    const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    c.day = (uint8_t)(doy - (153 * mp + 2) / 5 + 1);
    c.month = (uint8_t)(mp < 10 ? mp + 3 : mp - 9);
    c.year = (int32_t)(yoe + era * 400 + (c.month <= 2));
    const int64_t wd = (days + 4) % 7; /* 1970-01-01 was a Thursday */
    c.weekday = (uint8_t)(wd < 0 ? wd + 7 : wd);
    return c;
}

/* UTC of 01:00 on the last Sunday of the given month (March or October: 31 days). */
static int64_t last_sunday_0100_utc(int32_t year, uint8_t month)
{
    timeutil_civil_t c = {.year = year, .month = month, .day = 31, .hour = 1};
    const timeutil_civil_t d = timeutil_from_utc(timeutil_to_utc(&c));
    c.day = (uint8_t)(31 - d.weekday);
    return timeutil_to_utc(&c);
}

int16_t timeutil_cet_offset_min(int64_t utc)
{
    const int32_t year = timeutil_from_utc(utc).year;
    const bool summer =
        utc >= last_sunday_0100_utc(year, 3) && utc < last_sunday_0100_utc(year, 10);
    return summer ? 120 : 60;
}

void timeutil_easter(int32_t year, uint8_t *month, uint8_t *day)
{
    const int32_t a = year % 19, b = year / 100, c = year % 100;
    const int32_t g = (b - (b + 8) / 25 + 1) / 3;
    const int32_t h = (19 * a + b - b / 4 - g + 15) % 30;               /* epact-like offset */
    const int32_t l = (32 + 2 * (b % 4) + 2 * (c / 4) - h - c % 4) % 7; /* to the Sunday */
    const int32_t m = (a + 11 * h + 22 * l) / 451;
    const int32_t n = h + l - 7 * m + 114;
    *month = (uint8_t)(n / 31);
    *day = (uint8_t)(n % 31 + 1);
}
