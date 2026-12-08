# Plain make build (macOS: cc + curses + yacc + lex)
# atc needs yacc and lex (both ship with macOS developer tools).
PROG   = atc
YACC  ?= yacc
LEX   ?= lex
CC    ?= cc
CFLAGS += -std=c11 -O2
LDLIBS = -lcurses -lm

SRCS_C = extern.c graphics.c input.c list.c log.c main.c tunable.c update.c y.tab.c lex.yy.c

all: $(PROG)

y.tab.c: grammar.y
	$(YACC) grammar.y

lex.yy.c: lex.l
	$(LEX) lex.l

$(PROG): $(SRCS_C) def.h extern.h include.h struct.h tunable.h pathnames.h
	$(CC) $(CFLAGS) -o $@ $(SRCS_C) $(LDLIBS)

# atc reads its level files from /usr/local/share/games/atc (pathnames.h)
install:
	mkdir -p /usr/local/share/games/atc
	cp games/* /usr/local/share/games/atc/

clean:
	rm -f $(PROG) y.tab.c lex.yy.c

.PHONY: all install clean
