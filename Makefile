CC      := gcc
SRCS    := src/kgmap.c src/io_file.c src/ui_widgets.c src/render_common.c src/render_main.c src/export_png.c src/render_3d.c
OBJS    := $(patsubst src/%.c,build/%.o,$(SRCS))
CFLAGS  := -O2 -Wall -finput-charset=UTF-8 -fexec-charset=UTF-8 -Isrc

ifeq ($(OS),Windows_NT)
  TARGET   := kgmap.exe
  SDL_CFLG := $(shell pkg-config --cflags sdl2 SDL2_ttf)
  SDL_LIBS := $(shell pkg-config --libs sdl2 SDL2_ttf) -mwindows
else
  TARGET   := kgmap
  SDL_CFLG := $(shell sdl2-config --cflags)
  SDL_LIBS := $(shell sdl2-config --libs) -lSDL2_ttf -lm
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(SDL_LIBS)

build/%.o: src/%.c src/kgmap.h | build
	$(CC) $(CFLAGS) $(SDL_CFLG) -c $< -o $@

build/render_common.o: src/tile_icons.h

build:
	mkdir -p build

clean:
	rm -rf build $(TARGET)
