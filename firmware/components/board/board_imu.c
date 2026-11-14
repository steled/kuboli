#include "board_imu.h"

#include "board_i2c.h"
#include "board_pins.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* QST QMI8658A Datasheet Rev A: register map, Table 22 (CTRL1/2/7), sensitivity table (LSB/g) */
#define REG_WHO_AM_I 0x00
#define WHO_AM_I_VALUE 0x05
#define REG_CTRL1 0x02
#define CTRL1_ADDR_AI 0x40 /* auto increment; BE = 0 selects little-endian (default is BE = 1) */
#define REG_CTRL2 0x03
#define CTRL2_AFS_4G (1 << 4)
#define CTRL2_AODR_125HZ 0x06
#define REG_CTRL7 0x08
#define CTRL7_AEN 0x01
/* Wake on Motion, datasheet section 12 (Table 39) and 5.10 (CTRL9 protocol) */
#define CTRL1_INT2_EN 0x10
#define CTRL2_AODR_LP_21HZ 0x0D /* low power, 21 Hz, 58 % duty */
#define REG_CTRL9 0x0A
#define REG_CAL1_L 0x0B /* WoM threshold, mg; 0 = WoM off */
#define REG_CAL1_H 0x0C /* [7:6] pin and initial level, [5:0] blanking samples */
#define CAL1_H_INT2_LOW (0x1 << 6)
#define WOM_BLANKING 16
#define CTRL9_CMD_ACK 0x00
#define CTRL9_CMD_WRITE_WOM 0x08
#define REG_STATUSINT 0x2D
#define STATUSINT_CMD_DONE 0x80
#define REG_STATUS1 0x2F
#define STATUS1_WOM 0x04
#define REG_TEMP_L 0x33 /* TEMP_L, TEMP_H, AX_L .. AZ_H follow */
#define LSB_PER_G_4G 8192

#define I2C_FREQ_HZ 400000
#define I2C_TIMEOUT_MS 50

static const char *TAG = "board_imu";
static i2c_master_dev_handle_t s_dev;

static esp_err_t write_reg(uint8_t reg, uint8_t val)
{
    const uint8_t buf[2] = {reg, val};
    return i2c_master_transmit(s_dev, buf, sizeof(buf), I2C_TIMEOUT_MS);
}

static esp_err_t read_regs(uint8_t reg, uint8_t *buf, size_t len)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, buf, len, I2C_TIMEOUT_MS);
}

static esp_err_t ctrl9(uint8_t cmd);
static esp_err_t wom_exit(void);

esp_err_t board_imu_init(void)
{
    if (!s_dev) {
        i2c_master_bus_handle_t bus = board_i2c_bus();
        if (!bus) {
            return ESP_ERR_INVALID_STATE;
        }
        const i2c_device_config_t cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = BOARD_I2C_ADDR_QMI8658,
            .scl_speed_hz = I2C_FREQ_HZ,
        };
        esp_err_t err = i2c_master_bus_add_device(bus, &cfg, &s_dev);
        if (err != ESP_OK) {
            return err;
        }
    }
    uint8_t id = 0;
    esp_err_t err = read_regs(REG_WHO_AM_I, &id, 1);
    if (err != ESP_OK) {
        return err;
    }
    if (id != WHO_AM_I_VALUE) {
        ESP_LOGE(TAG, "unexpected WHO_AM_I 0x%02x", id);
        return ESP_ERR_NOT_FOUND;
    }
    /* the IMU keeps its state over a restart of the ESP32: after the night's deep sleep it was
     * still in Wake on Motion, and lying on a side was no longer seen (2026-11-14). So leave it
     * first, whatever it was in. */
    err = wom_exit();
    if (err != ESP_OK) {
        return err;
    }
    err = write_reg(REG_CTRL1, CTRL1_ADDR_AI);
    if (err == ESP_OK) {
        err = write_reg(REG_CTRL2, CTRL2_AFS_4G | CTRL2_AODR_125HZ);
    }
    if (err == ESP_OK) {
        err = write_reg(REG_CTRL7, CTRL7_AEN);
    }
    return err;
}

static int16_t to_mg(const uint8_t *le)
{
    int16_t raw = (int16_t)(le[0] | (le[1] << 8));
    return (int16_t)((int32_t)raw * 1000 / LSB_PER_G_4G);
}

esp_err_t board_imu_read(board_imu_sample_t *out)
{
    if (!s_dev || !out) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t r[8];
    esp_err_t err = read_regs(REG_TEMP_L, r, sizeof(r));
    if (err != ESP_OK) {
        return err;
    }
    /* T = TEMP_H + TEMP_L / 256 (datasheet, temperature sensor description) */
    out->temp_c = (float)(int8_t)r[1] + (float)r[0] / 256.0f;
    out->x_mg = to_mg(&r[2]);
    out->y_mg = to_mg(&r[4]);
    out->z_mg = to_mg(&r[6]);
    return ESP_OK;
}

/* the CTRL9 protocol (5.10.1): write the command, wait for STATUSINT.CmdDone, acknowledge */
static esp_err_t ctrl9(uint8_t cmd)
{
    esp_err_t err = write_reg(REG_CTRL9, cmd);
    /* up to 200 ms; one tick each (pdMS_TO_TICKS(1) is 0 at 100 Hz: no wait at all) */
    for (int i = 0; err == ESP_OK && i < 20; i++) {
        uint8_t st = 0;
        err = read_regs(REG_STATUSINT, &st, 1);
        if (err == ESP_OK && (st & STATUSINT_CMD_DONE)) {
            return write_reg(REG_CTRL9, CTRL9_CMD_ACK);
        }
        vTaskDelay(1);
    }
    return err == ESP_OK ? ESP_ERR_TIMEOUT : err;
}

/* section 12.6: sensors off, no threshold, the WoM command again */
static esp_err_t wom_exit(void)
{
    esp_err_t err = write_reg(REG_CTRL7, 0);
    if (err == ESP_OK) {
        err = write_reg(REG_CAL1_L, 0);
    }
    if (err == ESP_OK) {
        err = write_reg(REG_CAL1_H, 0);
    }
    return err == ESP_OK ? ctrl9(CTRL9_CMD_WRITE_WOM) : err;
}

esp_err_t board_imu_wom(bool on, uint8_t threshold_mg)
{
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    /* enter (Figure 26) and exit (12.6) both start with all sensors off */
    esp_err_t err = write_reg(REG_CTRL7, 0);
    if (err == ESP_OK && on) {
        err = write_reg(REG_CTRL2, CTRL2_AFS_4G | CTRL2_AODR_LP_21HZ);
    }
    if (err == ESP_OK) {
        err = write_reg(REG_CAL1_L, on ? threshold_mg : 0);
    }
    if (err == ESP_OK) {
        err = write_reg(REG_CAL1_H, on ? (CAL1_H_INT2_LOW | WOM_BLANKING) : 0);
    }
    if (err == ESP_OK) {
        err = ctrl9(CTRL9_CMD_WRITE_WOM);
    }
    if (err != ESP_OK) {
        return err;
    }
    if (on) { /* the accelerometer on, the WoM interrupt on INT2 (low until a motion) */
        err = write_reg(REG_CTRL7, CTRL7_AEN);
        if (err == ESP_OK) {
            err = write_reg(REG_CTRL1, CTRL1_ADDR_AI | CTRL1_INT2_EN);
        }
        return err;
    }
    return board_imu_init(); /* back to normal measuring (it leaves WoM once more: harmless) */
}

bool board_imu_wom_event(void)
{
    uint8_t st = 0;
    return s_dev && read_regs(REG_STATUS1, &st, 1) == ESP_OK && (st & STATUS1_WOM);
}
