# Plain make build (macOS: cc + curses)
# Two binaries: canfield (the game) and cfscores (the score reader).
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

all: canfield cfscores

canfield: canfield.c pathnames.h
	$(CC) $(CFLAGS) -o $@ canfield.c $(LDLIBS)

cfscores: cfscores.c pathnames.h
	$(CC) $(CFLAGS) -o $@ cfscores.c

# canfield writes its score file to /usr/local/var/games (pathnames.h)
install:
	mkdir -p /usr/local/var/games
	touch /usr/local/var/games/cfscores
	chmod 666 /usr/local/var/games/cfscores

clean:
	rm -f canfield cfscores

.PHONY: all install clean
