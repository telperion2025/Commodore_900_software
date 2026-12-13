# phantasia - BSD Phantasia for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# Two stages, as upstream: setup turns monsters.asc into the binary data
# files (built here, so the records have Coherent's own layout), then the
# game. The game computes in double: -f at link, -lm.

OBJS=	main.o fight.o io.o interplayer.o gamesupport.o misc.o phantglobs.o
DATA=	characs gold lastdead mess monsters motd scoreboard void

all: phantasia setup characs
	echo phantasia ready

phantasia: $(OBJS)
	cc -i -f $(OBJS) -lc900 -lm
	mv l.out phantasia

setup: setup.o phantglobs.o
	cc -i -f setup.o phantglobs.o -lc900 -lm
	mv l.out setup

characs: setup monsters.asc
	./setup -m monsters.asc

$(OBJS) setup.o: include.h macros.h phantdefs.h phantglobs.h phantstruct.h pathnames.h

install: all
	-mkdir /usr/games
	-mkdir /usr/games/lib
	-mkdir /usr/games/lib/phantasia
	cp phantasia /usr/games/phantasia
	cp $(DATA) /usr/games/lib/phantasia

clean:
	rm -f phantasia setup l.out *.o $(DATA)
