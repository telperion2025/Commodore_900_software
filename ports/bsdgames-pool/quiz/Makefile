# Plain make build (no curses needed)
PROG   = quiz
SRCS   = quiz.c rxp.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS =

$(PROG): $(SRCS) quiz.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

# quiz reads its database from /usr/local/share/games/quiz.db (pathnames.h)
install:
	mkdir -p /usr/local/share/games/quiz.db
	cp datfiles/* /usr/local/share/games/quiz.db/

clean:
	rm -f $(PROG)

.PHONY: install clean
