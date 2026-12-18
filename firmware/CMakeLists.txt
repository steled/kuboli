cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(kuboli)

# LVGL's FreeRTOS layer (two draw threads, docs/hardware.md) includes freertos/atomic.h, whose
# unused static inline helpers warn in that one file
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
idf_component_get_property(lvgl_dir lvgl__lvgl COMPONENT_DIR)
set_source_files_properties("${lvgl_dir}/src/osal/lv_freertos.c" TARGET_DIRECTORY ${lvgl_lib}
                            PROPERTIES COMPILE_OPTIONS "-Wno-unused-function")
