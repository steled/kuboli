idf_component_register(SRCS "fwupdate.c" INCLUDE_DIRS "include" REQUIRES texts)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
