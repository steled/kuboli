idf_component_register(SRCS "pet_core.c" "pet_balance.c" INCLUDE_DIRS "include" REQUIRES timeutil)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
