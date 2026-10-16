#ifndef BOARD_I2C_H
#define BOARD_I2C_H

#include <stddef.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "esp_err.h"

/* Creates the shared I2C master bus (idempotent). */
esp_err_t board_i2c_init(void);

/* Returns the bus handle, or NULL before board_i2c_init(). */
i2c_master_bus_handle_t board_i2c_bus(void);

/* Probes all 7-bit addresses 0x08..0x77 and writes responding ones to found[].
 * Returns the number of responding devices (may exceed max; only max are stored). */
size_t board_i2c_scan(uint8_t *found, size_t max);

/* Logs a scan and compares it with the devices expected on this board.
 * Returns ESP_OK if every expected device answered. */
esp_err_t board_i2c_check(void);

#endif
