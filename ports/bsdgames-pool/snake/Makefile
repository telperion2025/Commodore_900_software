# Plain make build (macOS: cc + curses)
# snake writes its score file to /usr/local/var/games/snakerawscores (pathnames.h)
PROG   = snake
SCOREPROG = snscore
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

all: $(PROG) $(SCOREPROG)

$(PROG): snake.c pathnames.h
	$(CC) $(CFLAGS) -o $@ snake.c $(LDLIBS)

$(SCOREPROG): snscore.c
	$(CC) $(CFLAGS) -o $@ snscore.c

install:
	mkdir -p /usr/local/var/games
	touch /usr/local/var/games/snakerawscores
	chmod 666 /usr/local/var/games/snakerawscores
	cp $(PROG) $(SCOREPROG) /usr/local/bin/ || true

clean:
	rm -f $(PROG) $(SCOREPROG)

.PHONY: all install clean
