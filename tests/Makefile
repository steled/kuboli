CC ?= gcc
COMP := ../firmware/components
CFLAGS := -std=c11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
          -fno-sanitize-recover=all -I$(COMP)/pet_core/include -I$(COMP)/storage/include \
          -I$(COMP)/gesture/include
SRCS := test_main.c $(COMP)/pet_core/pet_core.c $(COMP)/storage/storage.c \
        $(COMP)/gesture/gesture_shake.c

.PHONY: test clean
test: build/test_all
	./build/test_all

build/test_all: $(SRCS) | build
	$(CC) $(CFLAGS) $(SRCS) -o $@

build:
	mkdir -p build

clean:
	rm -rf build
