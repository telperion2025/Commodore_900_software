# SOKO-style plain make build (macOS: cc + curses)
PROG   = hangman
SRCS   = endgame.c extern.c getguess.c getword.c main.c playgame.c prdata.c prman.c prword.c setup.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) hangman.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
