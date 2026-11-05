# The texts the child and the parents see (ADR 0005): one table, no ESP-IDF headers (the
# simulator and the host tests build the same files).
idf_component_register(SRCS "texts.c" INCLUDE_DIRS "include")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
