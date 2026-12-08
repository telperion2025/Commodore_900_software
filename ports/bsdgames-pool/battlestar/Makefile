# Plain make build (macOS: cc + curses)
PROG   = battlestar
SRCS   = battlestar.c command1.c command2.c command3.c command4.c command5.c command6.c command7.c cypher.c dayfile.c dayobjs.c fly.c getcom.c globals.c init.c misc.c nightfile.c nightobjs.c parse.c room.c save.c words.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) externs.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
