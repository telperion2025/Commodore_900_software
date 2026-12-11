# adventure - BSD Colossal Cave for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# As upstream: setup turns the glorkz database into data.c, which is
# compiled into the game.

OBJS=	main.o init.o done.o save.o subr.o vocab.o wizard.o io.o data.o crc.o

adventure: $(OBJS)
	cc $(OBJS) -lc900
	mv l.out adventure

setup: setup.c crc.c hdr.h
	cc -O setup.c crc.c -lc900
	mv l.out setup

data.c: glorkz setup
	./setup glorkz >data.c

$(OBJS): hdr.h

install: adventure
	-mkdir /usr/games
	cp adventure /usr/games/adventure

clean:
	rm -f adventure setup data.c l.out *.o
