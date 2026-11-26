CC ?= gcc
COMP := ../firmware/components
CFLAGS := -std=c11 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
          -fno-sanitize-recover=all -I$(COMP)/pet_core/include -I$(COMP)/pet_core -I$(COMP)/storage/include \
          -I$(COMP)/gesture/include -I$(COMP)/timeutil/include -I$(COMP)/minigame/include -I$(COMP)/selftest/include -I$(COMP)/fwupdate/include -I$(COMP)/texts/include -I$(COMP)/sounds/include
SRCS := test_main.c test_pet.c test_save.c save_sample.c test_props.c test_games.c test_silly.c test_selftest.c $(COMP)/selftest/selftest.c test_fwupdate.c test_texts.c $(COMP)/fwupdate/fwupdate.c $(COMP)/texts/texts.c $(COMP)/minigame/hide.c $(COMP)/minigame/ball.c $(COMP)/minigame/catch.c $(COMP)/minigame/maze.c $(COMP)/minigame/memory.c $(COMP)/minigame/silly.c $(COMP)/sounds/sounds.c $(COMP)/pet_core/pet_core.c $(COMP)/pet_core/pet_balance.c \
        $(COMP)/storage/storage.c $(COMP)/storage/save.c \
        $(COMP)/gesture/gesture_shake.c $(COMP)/gesture/gesture_keys.c $(COMP)/timeutil/timeutil.c

.PHONY: test clean
test: build/test_all
	./build/test_all

HDRS := $(wildcard $(COMP)/*/include/*.h $(COMP)/*/include/*.def $(COMP)/pet_core/*.h) test_common.h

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
	    test_cov-gesture_shake.gcda test_cov-storage.gcda test_cov-save.gcda | grep -A4 -E "^File '.*components/"

# Week simulation for balancing (phase 5): make -C tests sim [SCENARIO=normal|forgotten|weekend_off|late_breakfast]
SCENARIO ?= normal
.PHONY: sim
sim: build/pet_sim
	./build/pet_sim $(SCENARIO)

build/pet_sim: ../tools/pet_sim/pet_sim.c $(COMP)/pet_core/pet_core.c $(COMP)/pet_core/pet_balance.c \
               $(COMP)/timeutil/timeutil.c $(HDRS) | build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

# libFuzzer run of the save game parser (phase 7, needs clang):
#   make -C tests fuzz [FUZZ_SECONDS=600]
CLANG ?= clang
FUZZ_SECONDS ?= 60
.PHONY: fuzz
fuzz: | build
	$(CLANG) -std=c11 -g -O1 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all \
	    $(filter -I%,$(CFLAGS)) fuzz/fuzz_save.c $(COMP)/storage/save.c $(COMP)/storage/storage.c \
	    -o build/fuzz_save
	mkdir -p build/fuzz-corpus
	./build/fuzz_save -max_total_time=$(FUZZ_SECONDS) -max_len=1024 -print_final_stats=1 \
	    build/fuzz-corpus

# The frozen sample save of a shipped version (ADR 0021): make -C tests fixture VERSION=v0.9.0
.PHONY: fixture
fixture: | build
	test -n "$(VERSION)" && test ! -e fixtures/saves/$(VERSION).bin
	$(CC) $(CFLAGS) -I. tools/gen_save.c save_sample.c $(COMP)/storage/save.c $(COMP)/storage/storage.c $(COMP)/pet_core/pet_core.c \
	    $(COMP)/pet_core/pet_balance.c $(COMP)/timeutil/timeutil.c -o build/gen_save
	./build/gen_save fixtures/saves/$(VERSION).bin
