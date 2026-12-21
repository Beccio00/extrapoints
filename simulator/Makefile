SRC = ../Dino/Source
MOCK = ../tests/mock
GAME = $(SRC)/game.c $(SRC)/display.c $(SRC)/GLCD/AsciiLib.c $(SRC)/timer/IRQ_timer.c
SOURCES = main.c panel.c audio.c $(MOCK)/lcd.c $(GAME)
CPPFLAGS += -I$(SRC) -I$(MOCK)
CFLAGS += -std=c11 -O2 -g -Wall -Wextra -Werror

ifneq ($(shell pkg-config --exists sdl2 && echo yes),)
CPPFLAGS += $(shell pkg-config --cflags sdl2)
LDLIBS += $(shell pkg-config --libs sdl2)
else
SDK = $(lastword $(sort $(wildcard $(HOME)/.local/share/flatpak/runtime/org.freedesktop.Sdk/$(shell uname -m)/*/active/files/include/SDL2/SDL.h)))
ifneq ($(SDK),)
INC = $(patsubst %/SDL2/SDL.h,%,$(SDK))
CPPFLAGS += -I$(INC)/SDL2 -idirafter $(INC)
LDLIBS += -l:libSDL2-2.0.so.0
else
$(error Servono gli header SDL2, ad esempio libsdl2-dev)
endif
endif

.PHONY: run test
claude-run: $(SOURCES) simulator.h $(MOCK)/*.h $(SRC)/*.h $(SRC)/GLCD/*.h $(SRC)/timer/timer.h Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDLIBS) -o $@

run: claude-run
	./claude-run

test: claude-run
	./claude-run --test
