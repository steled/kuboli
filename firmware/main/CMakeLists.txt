idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES board gesture pet_core storage esp_timer)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
