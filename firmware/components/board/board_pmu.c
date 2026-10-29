#include "board_pmu.h"

#include "board_i2c.h"
#include "board_pins.h"

/* AXP2101 Datasheet V1.0, section 6.13.2 */
#define REG_STATUS1 0x00    /* [5] VBUS good, [3] battery present */
#define REG_STATUS2 0x01    /* [6:5] current direction, [2:0] charging status */
#define REG_CHG_CTRL 0x18   /* [3] fuel gauge, [1] cell charging enable (XPowersLib, hardware.md) */
#define REG_PWRON_SRC 0x20  /* power-on source flags */
#define REG_PWROFF_SRC 0x21 /* power-off source flags */
#define REG_LEVELS 0x27     /* [5:4] IRQLEVEL, [3:2] OFFLEVEL, [1:0] ONLEVEL */
#define REG_VBAT_H 0x34     /* [5:0] vbat[13:8]; read high byte first (section 6.10) */
#define REG_BAT_PCT 0xA4    /* fuel gauge battery percentage */
#define REG_CV_CHG 0x64     /* [2:0] charge voltage: 1 = 4.0 V, 2 = 4.1 V, 3 = 4.2 V (POR) */
#define REG_DCDC_EN 0x80    /* [4:0] DCDC5..1 enable */
#define REG_DCDC_PWM 0x81   /* [5:2] DCDC4..1 always PWM (0 = auto PWM/PFM) */
#define REG_LDO_EN0 0x90    /* [0] ALDO1 ... (section 6.13.2.75; bit 4 is BLDO1, misprinted) */
#define REG_LDO_EN1 0x91    /* [0] DLDO2 */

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

/* The only register Kuboli writes (phase 8, user decision 2026-10-18): the charge voltage.
 * It falls back to 4.2 V on a power-on reset of the PMIC, so this runs on every start. */
esp_err_t board_pmu_set_charge_voltage(uint16_t mv)
{
    uint8_t code;
    switch (mv) {
    case 4000:
        code = 1;
        break;
    case 4100:
        code = 2;
        break;
    case 4200:
        code = 3;
        break;
    default:
        return ESP_ERR_INVALID_ARG; /* 4.35 / 4.4 V are for other cell types */
    }
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t v = 0;
    esp_err_t err = read_regs(REG_CV_CHG, &v, 1);
    if (err != ESP_OK) {
        return err;
    }
    const uint8_t w[2] = {REG_CV_CHG, (uint8_t)((v & ~0x07u) | code)};
    err = i2c_master_transmit(s_dev, w, sizeof(w), I2C_TIMEOUT_MS);
    if (err == ESP_OK) {
        err = read_regs(REG_CV_CHG, &v, 1);
    }
    return err == ESP_OK && (v & 0x07u) != code ? ESP_FAIL : err;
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

esp_err_t board_pmu_power_info(board_pmu_power_info_t *out)
{
    static const uint16_t on_ms[4] = {128, 512, 1000, 2000};
    static const uint16_t off_ms[4] = {4000, 6000, 8000, 10000};
    static const uint16_t irq_ms[4] = {1000, 1500, 2000, 2500};
    if (!s_dev || !out) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t src[2], lv;
    esp_err_t err = read_regs(REG_PWRON_SRC, src, sizeof(src));
    if (err == ESP_OK) {
        err = read_regs(REG_LEVELS, &lv, 1);
    }
    if (err != ESP_OK) {
        return err;
    }
    out->pwron_src = src[0];
    out->pwroff_src = src[1];
    out->on_level_ms = on_ms[lv & 0x3];
    out->off_level_ms = off_ms[(lv >> 2) & 0x3];
    out->irq_level_ms = irq_ms[(lv >> 4) & 0x3];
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

/* Phase 8 test (2026-10-21): ALDO1 feeds only the analog part of the ES8311 and ES7210 (A3V3,
 * docs/hardware.md). Switched off, no sound comes out; does the board then draw less? */
/* Charging on or off (phase 8 power measurement, 2026-10-29): with charging off, USB powers only
 * the system and a meter in the cable reads Kuboli's own consumption. The bit survives as long as
 * the battery is connected, so every start switches charging on again (main.c). */
esp_err_t board_pmu_set_charging(bool on)
{
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t v = 0;
    esp_err_t err = read_regs(REG_CHG_CTRL, &v, 1);
    if (err != ESP_OK) {
        return err;
    }
    const uint8_t w[2] = {REG_CHG_CTRL, on ? (uint8_t)(v | 0x02u) : (uint8_t)(v & ~0x02u)};
    return i2c_master_transmit(s_dev, w, sizeof(w), I2C_TIMEOUT_MS);
}

esp_err_t board_pmu_set_aldo1(bool on)
{
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t v = 0;
    esp_err_t err = read_regs(REG_LDO_EN0, &v, 1);
    if (err != ESP_OK) {
        return err;
    }
    const uint8_t want = on ? (uint8_t)(v | 0x01u) : (uint8_t)(v & ~0x01u);
    const uint8_t w[2] = {REG_LDO_EN0, want};
    err = i2c_master_transmit(s_dev, w, sizeof(w), I2C_TIMEOUT_MS);
    if (err == ESP_OK) {
        err = read_regs(REG_LDO_EN0, &v, 1);
    }
    return err == ESP_OK && v != want ? ESP_FAIL : err;
}

static esp_err_t update_reg(uint8_t reg, uint8_t clear)
{
    uint8_t v = 0;
    esp_err_t err = read_regs(reg, &v, 1);
    if (err != ESP_OK) {
        return err;
    }
    const uint8_t want = (uint8_t)(v & ~clear);
    const uint8_t w[2] = {reg, want};
    err = i2c_master_transmit(s_dev, w, sizeof(w), I2C_TIMEOUT_MS);
    if (err == ESP_OK) {
        err = read_regs(reg, &v, 1);
    }
    return err == ESP_OK && v != want ? ESP_FAIL : err;
}

/* Phase 8 (2026-10-21): the eFuse defaults switch on every output, but only DCDC1 (VCC3V3),
 * ALDO1 (A3V3) and RTCLDO are used: DCDC2-4 have no inductor, the other LDO nets end at their
 * capacitors (schematic). DCDC1 and ALDO1 are never touched here. */
esp_err_t board_pmu_unused_rails_off(void)
{
    if (!s_dev) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = update_reg(REG_DCDC_EN, 0x0E); /* DCDC2, DCDC3, DCDC4 */
    if (err == ESP_OK) {
        err = update_reg(REG_LDO_EN0, 0xFE); /* ALDO2-4, BLDO1-2, CPUSLDO, DLDO1 */
    }
    if (err == ESP_OK) {
        err = update_reg(REG_LDO_EN1, 0x01); /* DLDO2 */
    }
    return err;
}

esp_err_t board_pmu_rails(uint8_t *dcdc, uint8_t *ldo0, uint8_t *ldo1)
{
    if (!s_dev || !dcdc || !ldo0 || !ldo1) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = read_regs(REG_DCDC_EN, dcdc, 1);
    if (err == ESP_OK) {
        err = read_regs(REG_LDO_EN0, ldo0, 1);
    }
    if (err == ESP_OK) {
        err = read_regs(REG_LDO_EN1, ldo1, 1);
    }
    return err;
}

esp_err_t board_pmu_dcdc_pwm(uint8_t *pwm)
{
    return s_dev && pwm ? read_regs(REG_DCDC_PWM, pwm, 1) : ESP_ERR_INVALID_STATE;
}
