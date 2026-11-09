#ifndef BOARD_PINS_H
#define BOARD_PINS_H

/* Pin and address map of the Waveshare ESP32-S3-Touch-AMOLED-2.16.
 * Sources for every value: docs/hardware.md (schematic page 1, BSP v2.0.1). */

/* Shared I2C bus, external 2.2 kOhm pull-ups to 3.3 V */
#define BOARD_I2C_SDA 15
#define BOARD_I2C_SCL 14

/* Display CO5300, QSPI on SPI2 */
#define BOARD_LCD_CS 12
#define BOARD_LCD_SCLK 38
#define BOARD_LCD_D0 4
#define BOARD_LCD_D1 5
#define BOARD_LCD_D2 6
#define BOARD_LCD_D3 7
#define BOARD_LCD_RST 39
#define BOARD_LCD_H_RES 480
#define BOARD_LCD_V_RES 480

/* Touch CST9220 on the shared I2C bus */
#define BOARD_TOUCH_INT 11
#define BOARD_TOUCH_RST 40

/* Audio: I2S to ES8311 (DAC), ES7210 (mic ADC) on DIN; NS4150B amplifier enable */
#define BOARD_I2S_MCLK 42
#define BOARD_I2S_BCLK 9
#define BOARD_I2S_WS 45
#define BOARD_I2S_DOUT 8
#define BOARD_I2S_DIN 10
#define BOARD_PA_EN 46

/* TF card, SDMMC 1-bit (D1/D2 not connected) */
#define BOARD_SD_CLK 2
#define BOARD_SD_CMD 1
#define BOARD_SD_D0 3

/* Keys: BOOT and KEY3 active LOW; PWR (AXP2101 PWRON mirrored via BSS138) active HIGH */
#define BOARD_KEY_BOOT_GPIO 0
#define BOARD_KEY_PWR_GPIO 16
#define BOARD_KEY_3_GPIO 18

/* IMU interrupt lines (QMI8658A INT1 / INT2) [S] */
#define BOARD_IMU_INT1_GPIO 17
#define BOARD_IMU_INT2_GPIO 21

/* 7-bit I2C addresses */
#define BOARD_I2C_ADDR_ES8311 0x18
#define BOARD_I2C_ADDR_AXP2101 0x34
#define BOARD_I2C_ADDR_ES7210 0x40
#define BOARD_I2C_ADDR_PCF85063 0x51
#define BOARD_I2C_ADDR_TOUCH 0x5A
#define BOARD_I2C_ADDR_QMI8658 0x6B

#endif
