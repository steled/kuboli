idf_component_register(SRCS "gesture_shake.c" "gesture_keys.c" INCLUDE_DIRS "include")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
