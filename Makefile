# SkiFree - C rewrite (SDL2). Builds on Linux and Windows (MSYS2/MinGW-w64).
#
#   make            build build/skifree
#   make clean
#
# Dependencies:
#   Linux:  libsdl2-dev (Debian/Ubuntu) / SDL2-devel (Fedora)
#   MSYS2:  mingw-w64-x86_64-SDL2   (use mingw32-make)

CC        ?= gcc
SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null || pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell sdl2-config --libs 2>/dev/null || pkg-config --libs sdl2 2>/dev/null)
CFLAGS    ?= -O2 -std=c99 -Wall -Wextra

EXE        =
ifeq ($(OS),Windows_NT)
    EXE    = .exe
endif

TARGET     = build/skifree$(EXE)

all: $(TARGET)

$(TARGET): src/ski.c | build
	$(CC) $(CFLAGS) $(SDL_CFLAGS) src/ski.c -o $@ $(SDL_LIBS) -lm

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all clean
