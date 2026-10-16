idf_component_register(SRCS "board_i2c.c" INCLUDE_DIRS "include" REQUIRES esp_driver_i2c)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
