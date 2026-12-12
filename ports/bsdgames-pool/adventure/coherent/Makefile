# adventure - BSD Colossal Cave for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# setup turns the glorkz database into advent.dat, which the game reads
# into the heap (upstream compiled it in as data.c: too much for the 64K
# data segment).

OBJS=	main.o init.o done.o save.o subr.o vocab.o wizard.o io.o crc.o

all: adventure advent.dat
	echo adventure ready

adventure: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out adventure

setup: setup.c crc.c hdr.h
	cc -i -O setup.c crc.c -lc900
	mv l.out setup

advent.dat: glorkz setup
	./setup glorkz >advent.dat

$(OBJS): hdr.h

install: adventure advent.dat
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp adventure /usr/games/adventure
	cp advent.dat /usr/games/lib/advent.dat

clean:
	rm -f adventure setup advent.dat l.out *.o
