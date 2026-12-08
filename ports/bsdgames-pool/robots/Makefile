# Plain make build (macOS: cc + curses)
PROG   = robots
SRCS   = extern.c flush_in.c init_field.c main.c make_level.c move.c move_robs.c play_level.c query.c rnd_pos.c score.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) robots.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
