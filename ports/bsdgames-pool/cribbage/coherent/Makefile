# cribbage - BSD cribbage for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

OBJS=	cards.o crib.o extern.o instr.o io.o score.o support.o

cribbage: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out cribbage

$(OBJS): cribbage.h cribcur.h deck.h pathnames.h

install: cribbage
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp cribbage /usr/games/cribbage
	cp cribbage.n /usr/games/lib/cribbage.instr
	touch /usr/games/lib/criblog

clean:
	rm -f cribbage l.out *.o
