# Plain make build (macOS: cc + curses)
PROG   = gomoku
SRCS   = bdinit.c bdisp.c main.c makemove.c pickmove.c stoc.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) gomoku.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
