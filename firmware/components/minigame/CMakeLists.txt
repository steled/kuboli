idf_component_register(SRCS "hide.c" "ball.c" "catch.c" "maze.c" "memory.c" "silly.c" INCLUDE_DIRS "include")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
