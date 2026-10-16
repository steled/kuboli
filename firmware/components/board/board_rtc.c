#include "board_rtc.h"

#include "board_i2c.h"
#include "board_pins.h"

/* NXP PCF85063A data sheet Rev. 7: Table 19-28. Seconds..Years must be accessed in one go
 * (section 8.5). */
#define REG_SECONDS 0x04
#define SECONDS_OS 0x80 /* oscillator stop flag */
#define TIME_REGS 7     /* seconds, minutes, hours, days, weekdays, months, years */

#define I2C_FREQ_HZ 400000
#define I2C_TIMEOUT_MS 50

static i2c_master_dev_handle_t s_dev;

static uint8_t bcd2bin(uint8_t v)
{
    return (uint8_t)((v >> 4) * 10 + (v & 0x0F));
}

static uint8_t bin2bcd(uint8_t v)
{
    return (uint8_t)(((v / 10) << 4) | (v % 10));
}

esp_err_t board_rtc_init(void)
{
    if (s_dev) {
        return ESP_OK;
    }
    i2c_master_bus_handle_t bus = board_i2c_bus();
    if (!bus) {
        return ESP_ERR_INVALID_STATE;
    }
    const i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BOARD_I2C_ADDR_PCF85063,
        .scl_speed_hz = I2C_FREQ_HZ,
    };
    return i2c_master_bus_add_device(bus, &cfg, &s_dev);
}

esp_err_t board_rtc_get(board_rtc_time_t *t, bool *valid)
{
    if (!s_dev || !t || !valid) {
        return ESP_ERR_INVALID_STATE;
    }
    const uint8_t reg = REG_SECONDS;
    uint8_t r[TIME_REGS];
    esp_err_t err = i2c_master_transmit_receive(s_dev, &reg, 1, r, sizeof(r), I2C_TIMEOUT_MS);
    if (err != ESP_OK) {
        return err;
    }
    *valid = !(r[0] & SECONDS_OS);
    t->second = bcd2bin(r[0] & 0x7F);
    t->minute = bcd2bin(r[1] & 0x7F);
    t->hour = bcd2bin(r[2] & 0x3F); /* 24-hour mode (Control_1 12_24 = 0, default) */
    t->day = bcd2bin(r[3] & 0x3F);
    t->weekday = r[4] & 0x07;
    t->month = bcd2bin(r[5] & 0x1F);
    t->year = (uint16_t)(2000 + bcd2bin(r[6]));
    return ESP_OK;
}

esp_err_t board_rtc_set(const board_rtc_time_t *t)
{
    if (!s_dev || !t || !board_rtc_plausible(t, 2000)) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t buf[1 + TIME_REGS] = {
        REG_SECONDS,        bin2bcd(t->second), /* OS bit written as 0: clears the flag */
        bin2bcd(t->minute), bin2bcd(t->hour),   bin2bcd(t->day),
        t->weekday,         bin2bcd(t->month),  bin2bcd((uint8_t)(t->year - 2000)),
    };
    return i2c_master_transmit(s_dev, buf, sizeof(buf), I2C_TIMEOUT_MS);
}

bool board_rtc_plausible(const board_rtc_time_t *t, uint16_t min_year)
{
    static const uint8_t days_in_month[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (!t || t->year < min_year || t->year > 2099 || t->month < 1 || t->month > 12) {
        return false;
    }
    return t->day >= 1 && t->day <= days_in_month[t->month - 1] && t->hour <= 23 &&
           t->minute <= 59 && t->second <= 59 && t->weekday <= 6;
}
