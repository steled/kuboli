#ifndef BOARD_PMU_H
#define BOARD_PMU_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Access to the AXP2101 PMIC, read-only except the charge voltage. Register map: AXP2101
 * Datasheet V1.0, section 6.13.2. */

typedef enum {
    BOARD_PMU_CHG_TRICKLE = 0,
    BOARD_PMU_CHG_PRE = 1,
    BOARD_PMU_CHG_CC = 2,
    BOARD_PMU_CHG_CV = 3,
    BOARD_PMU_CHG_DONE = 4,
    BOARD_PMU_CHG_NONE = 5,
    BOARD_PMU_CHG_UNKNOWN = 6,
} board_pmu_charge_t;

typedef enum {
    BOARD_PMU_DIR_STANDBY = 0,
    BOARD_PMU_DIR_CHARGE = 1,
    BOARD_PMU_DIR_DISCHARGE = 2,
    BOARD_PMU_DIR_UNKNOWN = 3,
} board_pmu_dir_t;

typedef struct {
    bool vbus_good;
    bool battery_present;
    board_pmu_dir_t direction;
    board_pmu_charge_t charge;
    uint16_t vbat_mv;    /* ADC, 1 mV/LSB */
    uint8_t battery_pct; /* fuel gauge, 0..100 */
} board_pmu_status_t;

typedef struct {
    uint8_t pwron_src;     /* REG 20: [5] EN, [4] battery insert, [3] VBAT > 3.3 V, [2] VBUS insert,
                              [1] IRQ pin, [0] PWRON key */
    uint8_t pwroff_src;    /* REG 21: [7] die temp, [6] DCDC OV, [5] DCDC UV, [4] VBUS OV,
                              [3] VSYS UV, [2] EN, [1] software, [0] PWRON key */
    uint16_t on_level_ms;  /* PWRON hold time to power on */
    uint16_t off_level_ms; /* PWRON hold time to power off */
    uint16_t irq_level_ms; /* PWRON long-press IRQ time */
} board_pmu_power_info_t;

/* Registers the AXP2101 on the shared I2C bus (requires board_i2c_init()). */
esp_err_t board_pmu_init(void);

esp_err_t board_pmu_read(board_pmu_status_t *out);

/* Charge voltage limit (REG 0x64): 4000, 4100 or 4200 mV; verified by reading back. */
esp_err_t board_pmu_set_charge_voltage(uint16_t mv);

/* Reads power-on/-off sources and key timing (REG 20, 21, 27). */
esp_err_t board_pmu_power_info(board_pmu_power_info_t *out);

const char *board_pmu_charge_name(board_pmu_charge_t c);
const char *board_pmu_dir_name(board_pmu_dir_t d);

/* ALDO1 (analog supply of both audio codecs) on or off; read back and checked. */
esp_err_t board_pmu_set_aldo1(bool on);
/* Battery charging on/off (REG 0x18 bit 1); for power measurements, on again at every start. */
esp_err_t board_pmu_set_charging(bool on);
/* Enable registers of the outputs: DCDC (0x80), LDO (0x90, 0x91). */
esp_err_t board_pmu_rails(uint8_t *dcdc, uint8_t *ldo0, uint8_t *ldo1);
/* DCDC2-4 and all LDOs except ALDO1 off (unused on this board, schematic). */
esp_err_t board_pmu_unused_rails_off(void);
/* REG 0x81: forced PWM bits of DCDC1-4 (0 = auto PWM/PFM, saves power at light load). */
esp_err_t board_pmu_dcdc_pwm(uint8_t *pwm);

#endif
