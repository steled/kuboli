CC ?= gcc
COMP := ../firmware/components
CFLAGS := -std=c11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
          -fno-sanitize-recover=all -I$(COMP)/pet_core/include -I$(COMP)/pet_core -I$(COMP)/storage/include \
          -I$(COMP)/gesture/include -I$(COMP)/timeutil/include
SRCS := test_main.c test_pet.c $(COMP)/pet_core/pet_core.c $(COMP)/pet_core/pet_balance.c $(COMP)/storage/storage.c \
        $(COMP)/gesture/gesture_shake.c $(COMP)/timeutil/timeutil.c

.PHONY: test clean
test: build/test_all
	./build/test_all

HDRS := $(wildcard $(COMP)/*/include/*.h $(COMP)/pet_core/*.h) test_common.h

build/test_all: $(SRCS) $(HDRS) | build
	$(CC) $(CFLAGS) $(SRCS) -o $@

build:
	mkdir -p build

clean:
	rm -rf build

# Line and branch coverage of the hardware-independent components (gcov ships with gcc).
.PHONY: coverage
coverage: | build
	rm -rf build/cov && mkdir -p build/cov
	$(CC) -std=c11 -O0 -g --coverage $(filter -I%,$(CFLAGS)) $(SRCS) -o build/cov/test_cov
	cd build/cov && ./test_cov
	cd build/cov && gcov -b -n test_cov-pet_core.gcda \
	    test_cov-gesture_shake.gcda test_cov-storage.gcda | grep -A4 -E "^File '.*components/"

# Week simulation for balancing (phase 5): make -C tests sim [SCENARIO=normal|forgotten|weekend_off]
SCENARIO ?= normal
.PHONY: sim
sim: build/pet_sim
	./build/pet_sim $(SCENARIO)

build/pet_sim: ../tools/pet_sim/pet_sim.c $(COMP)/pet_core/pet_core.c $(COMP)/pet_core/pet_balance.c $(HDRS) | build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@
