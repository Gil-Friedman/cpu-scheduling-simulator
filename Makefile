CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude
.PHONY: all clean test demo
all: build/demo
build:
	mkdir -p build
build/scheduler.o: src/scheduler.c include/process.h include/scheduler.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
build/libscheduler.a: build/scheduler.o
	$(AR) rcs $@ $<
build/demo: src/demo.c build/libscheduler.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@
build/test: tests/test.c build/libscheduler.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -lm -o $@
demo: build/demo
	./build/demo
test: build/test
	./build/test
clean:
	rm -rf build
