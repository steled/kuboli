# UI (ADR 0016): LVGL + pet_core and other hardware-free components only, no ESP-IDF headers (the simulator builds the same files).
file(GLOB UI_ASSETS "assets/*.c")
idf_component_register(SRCS "ui.c" "ui_kuboli.c" "ui_parents.c" "ui_kids.c" "ui_pin.c" "ui_games.c" "ui_nightlight.c" "ui_silly.c" ${UI_ASSETS}
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "."
                       REQUIRES pet_core timeutil minigame fwupdate texts)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)
