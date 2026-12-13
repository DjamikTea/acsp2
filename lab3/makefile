# GNU Make, вариант 1. Основная операция из part2.
program_name := matrix
src_dir := src
bin_dir := bin
part2_dir := ../part2

compile_flags ?= -O2 -Wall -Wextra -std=c11
override compile_flags += -pipe
CPPFLAGS += -I$(part2_dir)
DEBUG ?= 0
LOG ?= 0

ifeq ($(shell uname -s),Darwin)
CPPFLAGS += -DOS_MACOS
else
CPPFLAGS += -DOS_LINUX
endif
ifeq ($(LOG),1)
CPPFLAGS += -DLOG
endif
ifeq ($(DEBUG),1)
override compile_flags := $(filter-out -O%,$(compile_flags)) -g -O0
asm_flags := -g
endif

objs := $(patsubst $(src_dir)/%.c,$(bin_dir)/%.o,$(wildcard $(src_dir)/*.c)) \
        $(patsubst $(src_dir)/%.S,$(bin_dir)/%.o,$(wildcard $(src_dir)/*.S)) \
        $(bin_dir)/rotate.o
bin := $(bin_dir)/$(program_name)
c_stamp := $(bin_dir)/c-flags.stamp
asm_stamp := $(bin_dir)/asm-flags.stamp

.PHONY: all run clean help FORCE test

all: $(bin)

$(bin): $(objs)
	$(CC) $(LDFLAGS) $^ -o $@

$(bin_dir):
	mkdir -p $@

$(c_stamp): FORCE | $(bin_dir)
	@printf '%s\n' '$(CC) $(CPPFLAGS) $(compile_flags)' > $@.tmp
	@cmp -s $@.tmp $@ || mv -f $@.tmp $@
	@rm -f $@.tmp

$(asm_stamp): FORCE | $(bin_dir)
	@printf '%s\n' '$(CC) $(asm_flags)' > $@.tmp
	@cmp -s $@.tmp $@ || mv -f $@.tmp $@
	@rm -f $@.tmp

FORCE:

$(bin_dir)/%.o: $(src_dir)/%.c $(c_stamp) | $(bin_dir)
	$(CC) $(CPPFLAGS) $(compile_flags) -MMD -MP -c $< -o $@

$(bin_dir)/%.o: $(src_dir)/%.S $(asm_stamp) | $(bin_dir)
	$(CC) $(asm_flags) -MMD -MP -c $< -o $@

$(bin_dir)/rotate.o: $(part2_dir)/rotate.S $(asm_stamp) | $(bin_dir)
	$(CC) $(asm_flags) -MMD -MP -c $< -o $@

INPUT ?= rng
OP ?= rotate
ARG ?=
MIN ?=
MAX ?=
SEED ?=
run_args = --input "$(INPUT)" --op "$(OP)" \
           $(if $(ARG),--arg "$(ARG)") \
           $(if $(MIN),--min "$(MIN)") \
           $(if $(MAX),--max "$(MAX)") \
           $(if $(SEED),--seed "$(SEED)")

run: $(bin)
ifeq ($(DEBUG),1)
	gdb -nx -q -ex 'break main' -ex run --args ./$(bin) $(run_args)
else
	./$(bin) $(run_args)
endif

test: $(bin)
	python3 test.py ./$(bin)

clean:
	rm -rf $(bin_dir)

help:
	@echo 'targets: all (default), run, test, clean, help'
	@echo 'run:   make run INPUT=rng|console|file OP=rotate|trace|sum|max ARG=<n|path>'
	@echo '       optional: MIN=<min> MAX=<max> SEED=<seed>'
	@echo 'build: make compile_flags="-O0 -g" LOG=1 DEBUG=1'

-include $(wildcard $(bin_dir)/*.d)
