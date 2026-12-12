# battlestar - BSD Battlestar for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# -f at link: floating point support (the snooze timer and fly.c use double).

OBJS=	battlestar.o command1.o command2.o command3.o command4.o \
	command5.o command6.o command7.o cypher.o dayfile.o dayobjs.o \
	fly.o getcom.o globals.o init.o misc.o nightfile.o nightobjs.o \
	parse.o room.o save.o words.o

battlestar: $(OBJS)
	cc -i -f $(OBJS) -lc900 -lm
	mv l.out battlestar

$(OBJS): externs.h

install: battlestar
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp battlestar /usr/games/battlestar
	touch /usr/games/lib/battlestar.log
	cp rooms /usr/games/lib/bstar.rooms
	cp roomtab /usr/games/lib/bstar.roomtab

clean:
	rm -f battlestar l.out *.o
