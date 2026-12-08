# Plain make build (macOS: cc + curses)
PROG   = cribbage
SRCS   = cards.c crib.c extern.c instr.c io.c score.c support.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) cribbage.h cribcur.h deck.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

# cribbage reads its instructions from /usr/local/share/games/cribbage.n
install:
	mkdir -p /usr/local/share/games
	cp cribbage.n /usr/local/share/games/
	mkdir -p /usr/local/var/games
	touch /usr/local/var/games/criblog
	chmod 666 /usr/local/var/games/criblog

clean:
	rm -f $(PROG)

.PHONY: install clean
