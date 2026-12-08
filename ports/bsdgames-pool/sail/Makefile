# Plain make build (macOS: cc + curses)
# One binary, two modes: play mode, and driver mode (sail -x) for multi-seat games.
PROG   = sail
SRCS   = main.c pl_main.c pl_1.c pl_2.c pl_3.c pl_4.c pl_5.c pl_6.c pl_7.c dr_main.c dr_1.c dr_2.c dr_3.c dr_4.c dr_5.c lo_main.c assorted.c game.c globals.c misc.c parties.c sync.c version.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) driver.h externs.h machdep.h player.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

# sail writes its log to /usr/local/var/games/saillog (pathnames.h)
install:
	mkdir -p /usr/local/var/games
	touch /usr/local/var/games/saillog
	chmod 664 /usr/local/var/games/saillog

clean:
	rm -f $(PROG)

.PHONY: install clean
