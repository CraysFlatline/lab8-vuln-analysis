CC := gcc
CFLAGS := -std=c11 -g -O0 -Wall -Wextra
ASAN_FLAGS := -fsanitize=address -fno-omit-frame-pointer
TARGET := build/session_log
ASAN_TARGET := build/session_log_asan
SRC := src/session_log.c

.PHONY: all asan clean

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $@

asan: $(ASAN_TARGET)

$(ASAN_TARGET): $(SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $(ASAN_FLAGS) $(SRC) -o $@

clean:
	rm -rf build
