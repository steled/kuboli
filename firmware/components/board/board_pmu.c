#include "board_pmu.h"

#include "board_i2c.h"
#include "board_pins.h"

/* AXP2101 Datasheet V1.0, section 6.13.2 */
#define REG_STATUS1 0x00 /* [5] VBUS good, [3] battery present */
#define REG_STATUS2 0x01 /* [6:5] current direction, [2:0] charging status */
#define REG_VBAT_H 0x34  /* [5:0] vbat[13:8]; read high byte first (section 6.10) */
#define REG_BAT_PCT 0xA4 /* fuel gauge battery percentage */

#define I2C_FREQ_HZ 400000
#define I2C_TIMEOUT_MS 50

static i2c_master_dev_handle_t s_dev;

esp_err_t board_pmu_init(void)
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
        .device_address = BOARD_I2C_ADDR_AXP2101,
        .scl_speed_hz = I2C_FREQ_HZ,
    };
    return i2c_master_bus_add_device(bus, &cfg, &s_dev);
}

static esp_err_t read_regs(uint8_t reg, uint8_t *buf, size_t len)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, buf, len, I2C_TIMEOUT_MS);
}

esp_err_t board_pmu_read(board_pmu_status_t *out)
{
    if (!s_dev || !out) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t st[2], vbat[2], pct;
    esp_err_t err = read_regs(REG_STATUS1, st, sizeof(st));
    if (err == ESP_OK) {
        err = read_regs(REG_VBAT_H, vbat, sizeof(vbat));
    }
    if (err == ESP_OK) {
        err = read_regs(REG_BAT_PCT, &pct, 1);
    }
    if (err != ESP_OK) {
        return err;
    }
    out->vbus_good = (st[0] >> 5) & 1;
    out->battery_present = (st[0] >> 3) & 1;
    uint8_t dir = (st[1] >> 5) & 0x3;
    out->direction = dir <= BOARD_PMU_DIR_DISCHARGE ? (board_pmu_dir_t)dir : BOARD_PMU_DIR_UNKNOWN;
    uint8_t chg = st[1] & 0x7;
    out->charge = chg <= BOARD_PMU_CHG_NONE ? (board_pmu_charge_t)chg : BOARD_PMU_CHG_UNKNOWN;
    out->vbat_mv = (uint16_t)(((vbat[0] & 0x3F) << 8) | vbat[1]);
    out->battery_pct = pct;
    return ESP_OK;
}

const char *board_pmu_charge_name(board_pmu_charge_t c)
{
    static const char *const names[] = {"trickle", "pre-charge",   "CC",     "CV",
                                        "done",    "not charging", "unknown"};
    return names[c <= BOARD_PMU_CHG_UNKNOWN ? c : BOARD_PMU_CHG_UNKNOWN];
}

const char *board_pmu_dir_name(board_pmu_dir_t d)
{
    static const char *const names[] = {"standby", "charge", "discharge", "unknown"};
    return names[d <= BOARD_PMU_DIR_UNKNOWN ? d : BOARD_PMU_DIR_UNKNOWN];
}
