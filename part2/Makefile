BUILD ?= build
CFLAGS ?= -O2 -Wall -Wextra -std=c11
ARGS ?= 3 --seed 1
DEBUG ?= 0
SANFLAGS ?=
UNAME_S := $(shell uname -s)

ifeq ($(DEBUG),1)
override CFLAGS := $(filter-out -O%,$(CFLAGS)) -g -O0
endif
override CFLAGS += $(SANFLAGS)

ifeq ($(UNAME_S),Darwin)
shared := $(BUILD)/librotate.dylib
shared_flags := -dynamiclib -Wl,-install_name,@rpath/librotate.dylib
runpath := -Wl,-rpath,@loader_path
else
shared := $(BUILD)/librotate.so
shared_flags := -shared
runpath := -Wl,-rpath,'$$ORIGIN'
endif

flags := $(BUILD)/flags.stamp
objects := $(addprefix $(BUILD)/,main.o rotation.o)

.PHONY: all run clean test sanitize memcheck bench FORCE
all: $(BUILD)/rotate $(BUILD)/rotate_shared

$(BUILD):
	mkdir -p $@

$(flags): FORCE | $(BUILD)
	@printf '%s\n' '$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS)' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

FORCE:

$(BUILD)/%.o: %.c $(flags) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: %.S $(flags) | $(BUILD)
	$(CC) $(CPPFLAGS) $(filter -g%,$(CFLAGS)) -fPIC -MMD -MP -c $< -o $@

$(BUILD)/librotate.a: $(BUILD)/rotate.o
	$(AR) rcs $@ $<

$(shared): $(BUILD)/rotate.o
	$(CC) $(LDFLAGS) $(shared_flags) $< -o $@

$(BUILD)/rotate: $(objects) $(BUILD)/librotate.a
	$(CC) $(LDFLAGS) $(SANFLAGS) $^ -o $@

$(BUILD)/rotate_shared: $(objects) $(shared)
	$(CC) $(LDFLAGS) $(SANFLAGS) $(objects) -L$(BUILD) -lrotate $(runpath) -o $@

$(BUILD)/test_rotation: $(addprefix $(BUILD)/,test_rotation.o abi_test.o rotation.o librotate.a)
	$(CC) $(LDFLAGS) $(SANFLAGS) $^ -o $@

$(BUILD)/benchmark: $(addprefix $(BUILD)/,benchmark.o rotation.o librotate.a)
	$(CC) $(LDFLAGS) $(SANFLAGS) $^ -o $@

bench: $(BUILD)/benchmark
	./$(BUILD)/benchmark $(or $(N),64) $(or $(REPEATS),128)

test: all $(BUILD)/test_rotation
	./$(BUILD)/test_rotation $(or $(SEED),1)
	python3 test_cli.py ./$(BUILD)/rotate ./$(BUILD)/rotate_shared

sanitize:
	$(MAKE) BUILD=build/sanitize SANFLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' test

memcheck: $(BUILD)/test_rotation
	valgrind --error-exitcode=1 ./$(BUILD)/test_rotation $(or $(SEED),1)

run: $(BUILD)/rotate
ifeq ($(DEBUG),1)
	gdb -nx -q -ex 'break rotate_asm' -ex run --args ./$(BUILD)/rotate $(ARGS)
else
	./$(BUILD)/rotate $(ARGS)
endif

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/*.d)
