idf_component_register(SRCS "board_i2c.c" "board_pmu.c" "board_keys.c" "board_rtc.c" "board_imu.c"
                            "board_display.c" "board_touch.c" "board_audio.c" "board_sd.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c esp_driver_gpio esp_driver_spi esp_driver_i2s esp_driver_sdmmc sdmmc fatfs esp_lcd esp_timer)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
# The microphone lock (phase 11, ADR 0024): every call of i2s_channel_read, also from inside
# esp_codec_dev, goes to __wrap_i2s_channel_read in board_audio.c, which reads nothing; -u keeps
# it even without callers, so the network gate always finds it. Only the voice trial, a developer
# build (ADR 0029), reads the microphone; board_audio.c refuses it in any other build.
if(NOT CONFIG_KUBOLI_MICROPHONE)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=i2s_channel_read"
                                                     "-Wl,-u,__wrap_i2s_channel_read")
endif()
