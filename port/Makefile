# Linux:   make            (needs libsdl2-dev)
# Windows: make CC=x86_64-w64-mingw32-gcc SDL_CONFIG=<path to mingw sdl2-config>
CC ?= gcc
SDL_CONFIG ?= sdl2-config
SRC := $(filter-out src/main_sdl.c,$(wildcard src/*.c))
CFLAGS ?= -O2 -std=c11 -Wall
SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS ?= $(shell $(SDL_CONFIG) --libs)
TARGET = hocus

ifneq ($(findstring mingw,$(shell $(CC) -dumpmachine)),)
TARGET = hocus.exe
RESOURCE = hocus-icon.o
WINDRES ?= $(shell $(CC) -print-prog-name=windres)
endif

$(TARGET): $(SRC) src/main_sdl.c $(RESOURCE)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ $^ $(SDL_LIBS) -lm

hocus-icon.o: hocus.rc hocus.ico
	"$(WINDRES)" -i hocus.rc -O coff -o $@

clean:
	rm -f $(TARGET) $(RESOURCE)
