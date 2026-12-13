BUILD := build
SEED ?= 2463534242

.PHONY: all print run test check clean FORCE
all: $(BUILD)/part1

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/part1: part1.S | $(BUILD)
	$(CC) -g -nostdlib -static -no-pie $< -o $@

print: $(BUILD)/part1_print
	./$(BUILD)/part1_print

$(BUILD)/part1_print: part1.S | $(BUILD)
	$(CC) -g -DPRINT -nostdlib -static -no-pie $< -o $@

$(BUILD)/seed: FORCE | $(BUILD)
	@printf '%s\n' '$(SEED)' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(BUILD)/selftest: part1.S $(BUILD)/seed | $(BUILD)
	$(CC) -g -DSELFTEST -DSEED=$(SEED) -nostdlib -static -no-pie $< -o $@

FORCE:

run: all
	./$(BUILD)/part1

test: $(BUILD)/selftest
	./$(BUILD)/selftest
	@echo 'OK: граничные значения и 1000000 случайных входов (seed=$(SEED))'

check: all
	python3 check.py ./$(BUILD)/part1

clean:
	rm -rf $(BUILD)
