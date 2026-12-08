# Plain make build (macOS: cc + curses)
PROG   = mille
SRCS   = comp.c end.c extern.c init.c mille.c misc.c move.c print.c roll.c save.c types.c varpush.c
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses

$(PROG): $(SRCS) mille.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

clean:
	rm -f $(PROG)

.PHONY: clean
