# atc - BSD air traffic control for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# The level-file parser is built with Coherent's own yacc; the scanner
# is hand-written at the end of grammar.y.

OBJS=	extern.o graphics.o input.o list.o log.o main.o tunable.o \
	update.o coh.o y.tab.o
HDRS=	include.h def.h struct.h extern.h tunable.h pathnames.h

atc: $(OBJS)
	cc -i -f $(OBJS) -lc900 -lm
	mv l.out atc

y.tab.c: grammar.y
	yacc grammar.y

y.tab.o: y.tab.c $(HDRS)
	cc -O -c y.tab.c

extern.o graphics.o input.o list.o log.o main.o tunable.o update.o coh.o: $(HDRS)

install: atc
	-mkdir /usr/games
	-mkdir /usr/games/lib
	-mkdir /usr/games/lib/atc
	cp games/* /usr/games/lib/atc
	cp atc /usr/games/atc
	touch /usr/games/lib/atc_score

clean:
	rm -f atc l.out *.o y.tab.c y.tab.h y.output
