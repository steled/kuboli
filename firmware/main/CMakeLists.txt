idf_component_register(SRCS "main.c" "diag.c" INCLUDE_DIRS "."
                       REQUIRES board gesture pet_core storage timeutil ui esp_timer esp_app_format)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
