cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# the voice trial (ADR 0029) needs ESP-SR, the other builds do not: a lockfile of its own, so a
# normal build never rewrites dependencies.lock (tools/container-build.sh passes it)
if(DEFINED KUBOLI_DEPENDENCIES_LOCK)
    idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_CURRENT_LIST_DIR}/${KUBOLI_DEPENDENCIES_LOCK}")
endif()
project(kuboli)

# LVGL's FreeRTOS layer (two draw threads, docs/hardware.md) includes freertos/atomic.h, whose
# unused static inline helpers warn in that one file
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
idf_component_get_property(lvgl_dir lvgl__lvgl COMPONENT_DIR)
set_source_files_properties("${lvgl_dir}/src/osal/lv_freertos.c" TARGET_DIRECTORY ${lvgl_lib}
                            PROPERTIES COMPILE_OPTIONS "-Wno-unused-function")
