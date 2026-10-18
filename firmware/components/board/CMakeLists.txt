idf_component_register(SRCS "board_i2c.c" "board_pmu.c" "board_keys.c" "board_rtc.c" "board_imu.c"
                            "board_display.c" "board_touch.c" "board_audio.c" "board_sd.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c esp_driver_gpio esp_driver_spi esp_driver_i2s esp_driver_sdmmc sdmmc fatfs esp_lcd esp_timer)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
