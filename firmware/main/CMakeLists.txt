idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES board pet_core storage)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
