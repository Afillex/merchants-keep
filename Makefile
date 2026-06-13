# Merchant's Keep — Makefile
# Prerequisites: brew install raylib

CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99 -Isrc
LDFLAGS = -lraylib -lm

# macOS: raylib installed via homebrew
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    RAYLIB_PREFIX := $(shell brew --prefix raylib 2>/dev/null)
    ifneq ($(RAYLIB_PREFIX),)
        CFLAGS += -I$(RAYLIB_PREFIX)/include
        LDFLAGS := -L$(RAYLIB_PREFIX)/lib $(LDFLAGS)
    endif
    LDFLAGS += -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
endif

SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=build/%.o)
TARGET = merchants_keep

.PHONY: all clean run

all: build $(TARGET)

build:
	mkdir -p build

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -rf build $(TARGET)
