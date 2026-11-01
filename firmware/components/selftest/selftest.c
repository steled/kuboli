#include "selftest.h"

#include <stdarg.h>
#include <stdio.h>

static st_item_t item(const char *name, st_result_t r, const char *fmt, ...)
{
    st_item_t it = {.name = name, .result = r};
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(it.detail, sizeof(it.detail), fmt, ap);
    va_end(ap);
    return it;
}

st_item_t st_init(const char *name, int err, const char *err_name)
{
    return item(name, err == 0 ? ST_PASS : ST_FAIL, "start: %s", err_name ? err_name : "?");
}

st_item_t st_i2c(int boot_err, const char *boot_name, int now_err, const char *now_name)
{
    const st_result_t r = now_err == 0 ? ST_PASS : ST_FAIL;
    if (boot_err == now_err) {
        return item("i2c", r, "%s", now_name ? now_name : "?");
    }
    return item("i2c", r, "%s (start: %s)", now_name ? now_name : "?", boot_name ? boot_name : "?");
}

st_item_t st_imu(int err, int16_t x_mg, int16_t y_mg, int16_t z_mg, float temp_c)
{
    if (err != 0) {
        return item("imu", ST_FAIL, "not read (%d)", err);
    }
    const int64_t g2 = (int64_t)x_mg * x_mg + (int64_t)y_mg * y_mg + (int64_t)z_mg * z_mg;
    int32_t g = 0; /* integer square root: no float maths needed */
    while ((int64_t)(g + 1) * (g + 1) <= g2) {
        g++;
    }
    const bool ok = g >= 850 && g <= 1150 && temp_c >= -10 && temp_c <= 70;
    return item("imu", ok ? ST_PASS : ST_FAIL, "gravity %ld mg (850..1150), %.0f C", (long)g,
                (double)temp_c);
}

st_item_t st_rtc(int err, bool valid, int year, int advanced_s)
{
    if (err != 0) {
        return item("rtc", ST_FAIL, "not read (%d)", err);
    }
    const bool ok = valid && year >= 2026 && advanced_s >= 1 && advanced_s <= 2;
    return item("rtc", ok ? ST_PASS : ST_FAIL, "%s, year %d, +%d s in 1.5 s",
                valid ? "kept its time" : "lost its time", year, advanced_s);
}

st_item_t st_battery(int err, bool present, bool vbus, uint16_t vbat_mv)
{
    if (err != 0) {
        return item("battery", ST_FAIL, "not read (%d)", err);
    }
    if (!present) {
        return item("battery", ST_FAIL, "none found%s", vbus ? " (on USB)" : "");
    }
    const bool ok = vbat_mv >= 3300 && vbat_mv <= 4250;
    return item("battery", ok ? ST_PASS : ST_FAIL, "%u mV (3300..4250)%s", (unsigned)vbat_mv,
                vbus ? ", on USB" : "");
}

st_item_t st_keys(uint32_t pressed, int keys)
{
    if (pressed == 0) {
        return item("keys", ST_PASS, "%d keys released", keys);
    }
    char held[32] = "";
    size_t o = 0;
    for (int k = 0; k < keys && o < sizeof(held); k++) {
        if ((pressed >> k) & 1u) {
            o += (size_t)snprintf(held + o, sizeof(held) - o, o ? ",%d" : "%d", k);
        }
    }
    return item("keys", ST_FAIL, "held: %s (stuck?)", held);
}

st_item_t st_psram(size_t bytes)
{
    const bool ok = bytes == 8u * 1024 * 1024;
    return item("psram", ok ? ST_PASS : ST_FAIL, "%u KB (8192)", (unsigned)(bytes / 1024));
}

st_item_t st_partitions(uint32_t found)
{
    static const char *const k_name[ST_PARTITIONS] = {"nvs",  "otadata",  "ota_0",
                                                      "save", "coredump", "ota_1"};
    const uint32_t all = (1u << ST_PARTITIONS) - 1;
    if ((found & all) == all) {
        return item("partitions", ST_PASS, "all %d", ST_PARTITIONS);
    }
    char missing[48] = "";
    size_t o = 0;
    for (int i = 0; i < ST_PARTITIONS && o < sizeof(missing); i++) {
        if (!((found >> i) & 1u)) {
            o += (size_t)snprintf(missing + o, sizeof(missing) - o, o ? " %s" : "%s", k_name[i]);
        }
    }
    return item("partitions", ST_FAIL, "missing: %s", missing);
}

st_item_t st_display(uint32_t flush_timeouts)
{
    return item("display", flush_timeouts == 0 ? ST_PASS : ST_FAIL, "%lu transfer timeouts",
                (unsigned long)flush_timeouts);
}

st_item_t st_sd(int err, bool not_inserted)
{
    if (err == 0) {
        return item("tf card", ST_PASS, "mounted");
    }
    if (not_inserted) {
        return item("tf card", ST_SKIP, "not inserted (optional)");
    }
    return item("tf card", ST_FAIL, "inserted, not readable (%d)", err);
}

int st_failed(const st_item_t *items, size_t n)
{
    int f = 0;
    for (size_t i = 0; i < n; i++) {
        f += items[i].result == ST_FAIL;
    }
    return f;
}
