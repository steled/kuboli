#ifndef BOARD_IMU_H
#define BOARD_IMU_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* QMI8658A accelerometer (gyroscope stays off). Register map: QST QMI8658A Datasheet Rev A,
 * section 5. */

typedef struct {
    int16_t x_mg;
    int16_t y_mg;
    int16_t z_mg;
    float temp_c;
} board_imu_sample_t;

/* Checks WHO_AM_I and enables the accelerometer (+-4 g, ~125 Hz). Requires board_i2c_init(). */
esp_err_t board_imu_init(void);

esp_err_t board_imu_read(board_imu_sample_t *out);

#endif
