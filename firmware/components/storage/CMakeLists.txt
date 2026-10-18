idf_component_register(SRCS "storage.c" "save.c" INCLUDE_DIRS "include" REQUIRES pet_core)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
