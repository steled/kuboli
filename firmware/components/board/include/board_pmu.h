#ifndef BOARD_PMU_H
#define BOARD_PMU_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Read-only access to the AXP2101 PMIC. Register map: AXP2101 Datasheet V1.0, section 6.13.2. */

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

/* Registers the AXP2101 on the shared I2C bus (requires board_i2c_init()). */
esp_err_t board_pmu_init(void);

esp_err_t board_pmu_read(board_pmu_status_t *out);

const char *board_pmu_charge_name(board_pmu_charge_t c);
const char *board_pmu_dir_name(board_pmu_dir_t d);

#endif
