# Plain make build (macOS: cc + curses)
PROG   = wump
SRCS   = wump.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

install:
	mkdir -p /usr/local/share/games
	cp wump.info /usr/local/share/games/

.PHONY: install

clean:
	rm -f $(PROG)

.PHONY: clean
