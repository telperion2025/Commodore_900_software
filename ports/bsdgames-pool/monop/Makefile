# Plain make build (macOS: cc + curses)
PROG   = monop
SRCS   = cards.c execute.c getinp.c houses.c jail.c misc.c monop.c morg.c print.c prop.c rent.c roll.c spec.c trade.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) monop.h deck.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
