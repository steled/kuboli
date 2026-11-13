idf_component_register(SRCS "main.c" "boardcheck.c" "crashinfo.c" "deepexp.c" "inject.c" "diag.c" "measure.c" "nightsleep.c" "perf.c" "persist.c" "powerlog.c" "power.c" "usbcmd.c" "update.c" INCLUDE_DIRS "."
                       REQUIRES board gesture pet_core selftest storage timeutil ui fwupdate texts nvs_flash esp_timer esp_app_format esp_psram
                                esp_partition app_update vfs esp_pm esp_driver_gpio esp_driver_usb_serial_jtag)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
