SRC = ../Dino/Source
TMP := $(shell mktemp -d)
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,bounds -I$(SRC)
INPUTS = $(SRC)/button_EXINT/IRQ_button.c $(SRC)/button_EXINT/lib_button.c \
         $(SRC)/RIT/IRQ_RIT.c $(SRC)/timer/IRQ_timer.c
DISPLAY = display_test.c mock/lcd.c $(SRC)/display.c $(SRC)/game.c $(SRC)/GLCD/AsciiLib.c

.PHONY: test previews
test:
	gcc -std=gnu90 -fsyntax-only -Imock -I$(SRC) $(SRC)/game.c $(SRC)/display.c
	gcc $(CFLAGS) game_test.c $(SRC)/game.c -o $(TMP)/game
	$(TMP)/game
	gcc $(CFLAGS) -Imock -I$(SRC)/RIT -I$(SRC)/adc -I$(SRC)/button_EXINT -I$(SRC)/timer \
	    board_test.c $(INPUTS) -o $(TMP)/board
	$(TMP)/board
	gcc $(CFLAGS) -Imock $(DISPLAY) -o $(TMP)/display
	$(TMP)/display

previews:
	gcc $(CFLAGS) -Imock -DPREVIEWS $(DISPLAY) -lpng -o $(TMP)/previews
	$(TMP)/previews
