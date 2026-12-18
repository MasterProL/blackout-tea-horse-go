CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude
DEPFLAGS := -MMD -MP

SRC := $(filter-out src/smoke.c,$(wildcard src/*.c))
OBJ := $(SRC:src/%.c=build/%.o)
DEP := $(OBJ:.o=.d)

.PHONY: all test batch sweep verify sanitize strict clean ui-test cli-test bench

all: build/tea_go

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(DEPFLAGS) $(CPPFLAGS) -c $< -o $@

build/tea_go: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

TEST_OBJ := $(filter-out build/main.o,$(OBJ))

build/rules_test: tests/rules_test.c $(TEST_OBJ) | build
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/rules_test.c $(TEST_OBJ) -o $@

build/compare_csv: tools/compare_csv.c | build
	$(CC) $(CFLAGS) $(DEPFLAGS) $(CPPFLAGS) $< -o $@

test: build/rules_test
	./build/rules_test

ui-test: build/tea_go
	tests/ui_test.sh

cli-test: build/tea_go
	tests/cli_test.sh

bench: build/tea_go
	./build/tea_go --mode batch --games 30 --out results/results.csv
	./build/tea_go --mode sweep --games 100

batch: build/tea_go
	./build/tea_go --mode batch --games 30 --out results/results.csv

SWEEP_GAMES ?= 100

sweep: build/tea_go
	./build/tea_go --mode sweep --games $(SWEEP_GAMES)

# Clean build + regression + determinism checks.  The sweep-vs-fresh
# b_aggression=2 comparison catches stale builds/state reuse.
verify: clean
	$(MAKE) build/compare_csv
	$(MAKE) all
	$(MAKE) test
	$(MAKE) ui-test
	$(MAKE) cli-test
	$(MAKE) batch
	$(MAKE) sweep
	./build/tea_go --mode batch --games 30 --out build/verify_batch_a.csv
	./build/tea_go --mode batch --games 30 --out build/verify_batch_b.csv
	./build/tea_go --mode sweep --games 30 --out build/verify_sweep_a.csv
	./build/tea_go --mode sweep --games 30 --out build/verify_sweep_b.csv
	./build/compare_csv build/verify_batch_a.csv build/verify_batch_b.csv
	./build/compare_csv build/verify_sweep_a.csv build/verify_sweep_b.csv
	./build/tea_go --mode batch --games 30 --out build/verify_b2_fresh.csv --set b_aggression=2
	./build/compare_csv --param b_aggression --value 2 build/verify_b2_fresh.csv build/verify_sweep_a.csv

# Optional memory/undefined-behavior build and run.  Leaves sanitizer objects
# in build/; run `make clean && make` afterward for a normal build.
SANITIZE_CFLAGS := -std=c11 -O1 -g -Wall -Wextra -Wpedantic \
	-fsanitize=address,undefined -fno-omit-frame-pointer

sanitize: clean
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" all
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" test
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" batch
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" sweep

# Optional warnings-as-errors build.  Leaves strict objects in build/; run
# `make clean && make` afterward for a normal build.
strict: clean
	$(MAKE) CFLAGS="$(CFLAGS) -Werror" all
	$(MAKE) CFLAGS="$(CFLAGS) -Werror" test

clean:
	rm -rf build

-include $(DEP)
