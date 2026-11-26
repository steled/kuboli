# Kuboli PC simulator (ADR 0016, ADR 0019): the firmware's ui and pet_core on LVGL with SDL2.
#   cmake -S simulator -B simulator/build -G Ninja && cmake --build simulator/build
#   simulator/build/kuboli_sim                 interactive window (WSLg)
#   simulator/build/kuboli_sim --test [NAME]   headless tests (--out DIR writes the screenshots)
#   -DKUBOLI_SIM_ASAN=ON                       with AddressSanitizer and UBSan (LVGL included,
#                                              on malloc instead of LVGL's own heap)
#   -DKUBOLI_SIM_M32=ON                        32 bit like the ESP32-S3 (LVGL's 96 KB heap as on
#                                              the board), tests only: no window (needs
#                                              gcc-multilib; SDL and zlib are not there in 32 bit)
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
option(KUBOLI_SIM_ASAN "AddressSanitizer and UBSan" OFF)
option(KUBOLI_SIM_M32 "32-bit tests without a window" OFF)
# which lines of the firmware's ui and pet_core the tests reach (tools/coverage.sh, ADR 0019)
option(KUBOLI_SIM_COVERAGE "gcov counters for the firmware sources" OFF)
if(KUBOLI_SIM_M32)
    add_compile_options(-m32)
    add_link_options(-m32)
    add_compile_definitions(KUBOLI_SIM_HEADLESS=1)
    # LVGL's C++ files are empty with our lv_conf.h; without this the link wants a 32-bit
    # libstdc++ (g++-multilib) for nothing
    set(CMAKE_CXX_IMPLICIT_LINK_LIBRARIES "")
endif()
if(KUBOLI_SIM_ASAN)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
    add_compile_definitions(KUBOLI_SIM_ASAN=1)
endif()
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(lvgl)

if(KUBOLI_SIM_ASAN)
    # LVGL 9.6 shifts negative values (lv_roller.c): harmless with gcc, not our code
    target_compile_options(lvgl PRIVATE -fno-sanitize=shift-base)
endif()

if(NOT KUBOLI_SIM_M32)
    find_package(SDL2 REQUIRED)
    find_package(ZLIB REQUIRED) # PNG screenshots
    target_link_libraries(lvgl PUBLIC SDL2::SDL2)
endif()

set(FW ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components)
file(GLOB UI_ASSETS ${FW}/ui/assets/*.c)
file(GLOB SIM_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.c)
add_executable(kuboli_sim
    main.c sim.c sim_check.c sim_kuboli.c sim_games.c png_write.c ${SIM_TESTS}
    ${FW}/ui/ui.c ${FW}/ui/ui_kuboli.c ${FW}/ui/ui_parents.c ${FW}/ui/ui_kids.c ${FW}/ui/ui_pin.c ${FW}/ui/ui_games.c ${FW}/ui/ui_nightlight.c ${FW}/ui/ui_silly.c ${UI_ASSETS}
    ${FW}/minigame/hide.c ${FW}/minigame/ball.c ${FW}/minigame/catch.c ${FW}/minigame/maze.c ${FW}/minigame/memory.c ${FW}/minigame/silly.c
    ${FW}/timeutil/timeutil.c ${FW}/fwupdate/fwupdate.c ${FW}/texts/texts.c
    ${FW}/pet_core/pet_core.c ${FW}/pet_core/pet_balance.c)
target_include_directories(kuboli_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FW}/ui ${FW}/ui/include ${FW}/pet_core/include ${FW}/minigame/include
    ${FW}/timeutil/include ${FW}/fwupdate/include ${FW}/texts/include)
target_compile_definitions(kuboli_sim PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)
target_compile_options(kuboli_sim PRIVATE -Wall -Wextra -Werror)
if(KUBOLI_SIM_COVERAGE)
    target_compile_options(kuboli_sim PRIVATE --coverage -O0)
    target_link_options(kuboli_sim PRIVATE --coverage)
    target_compile_definitions(kuboli_sim PRIVATE KUBOLI_SIM_COVERAGE=1)
endif()
target_link_libraries(kuboli_sim PRIVATE lvgl m)
set_target_properties(kuboli_sim PROPERTIES LINKER_LANGUAGE C) # no 32-bit libstdc++ needed
if(NOT KUBOLI_SIM_M32)
    target_link_libraries(kuboli_sim PRIVATE SDL2::SDL2 ZLIB::ZLIB)
    target_compile_definitions(kuboli_sim PRIVATE KUBOLI_SIM_ZLIB=1)
endif()
# the reference hashes of the screenshots (ADR 0019, step 7)
# (32 bit: its own file, the admin page shows the real LVGL heap use)
if(KUBOLI_SIM_M32)
    target_compile_definitions(kuboli_sim PRIVATE KUBOLI_SIM_GOLDEN="${CMAKE_CURRENT_SOURCE_DIR}/golden-m32.txt")
else()
    target_compile_definitions(kuboli_sim PRIVATE KUBOLI_SIM_GOLDEN="${CMAKE_CURRENT_SOURCE_DIR}/golden.txt")
endif()
