# Kuboli PC simulator (ADR 0016): the firmware's ui and pet_core on LVGL 9.5.0 with SDL2.
#   cmake -S simulator -B simulator/build -G Ninja && cmake --build simulator/build
#   simulator/build/kuboli_sim                 interactive window (WSLg)
#   simulator/build/kuboli_sim --scenes DIR    render reference scenes as PNG (headless)
cmake_minimum_required(VERSION 3.16)
project(kuboli_sim C CXX)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
# LVGL v9.6.0 (tag commit verified with `gh api repos/lvgl/lvgl/git/ref/tags/v9.6.0`), the same
# version as firmware/dependencies.lock.
FetchContent_Declare(lvgl
    URL https://github.com/lvgl/lvgl/archive/80ca777e37a2b176770726a02e07a6fb79ef0b39.tar.gz
    URL_HASH SHA256=1c10f77b8e5e7776366d56de5645958f3312b3926b71a2a811d819fc0ad0cbaa
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(lvgl)

find_package(SDL2 REQUIRED)
target_link_libraries(lvgl PUBLIC SDL2::SDL2)

set(FW ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components)
file(GLOB UI_ASSETS ${FW}/ui/assets/*.c)
add_executable(kuboli_sim
    main.c png_write.c
    ${FW}/ui/ui.c ${FW}/ui/ui_kuboli.c ${FW}/ui/ui_parents.c ${FW}/ui/ui_kids.c ${FW}/ui/ui_pin.c ${UI_ASSETS}
    ${FW}/timeutil/timeutil.c
    ${FW}/pet_core/pet_core.c ${FW}/pet_core/pet_balance.c)
target_include_directories(kuboli_sim PRIVATE ${FW}/ui ${FW}/ui/include ${FW}/pet_core/include
    ${FW}/timeutil/include)
target_compile_definitions(kuboli_sim PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)
target_compile_options(kuboli_sim PRIVATE -Wall -Wextra -Werror)
target_link_libraries(kuboli_sim PRIVATE lvgl SDL2::SDL2 m)
