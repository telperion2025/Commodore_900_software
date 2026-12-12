# monop - BSD Monopoly for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

OBJS=	cards.o execute.o getinp.o houses.o jail.o misc.o monop.o \
	morg.o print.o prop.o rent.o roll.o spec.o trade.o

monop: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out monop

$(OBJS): monop.h deck.h

install: monop
	-mkdir /usr/games
	cp monop /usr/games/monop

clean:
	rm -f monop l.out *.o
