# sail - BSD Sail (Wooden Ships & Iron Men) for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# One program: the player forks its own driver; `sail -s` lists the log.
# -f at link: floating point support (the score log uses float).

OBJS=	assorted.o dr_1.o dr_2.o dr_3.o dr_4.o dr_5.o dr_main.o game.o \
	globals.o lo_main.o main.o misc.o parties.o pl_1.o pl_2.o pl_3.o \
	pl_4.o pl_5.o pl_6.o pl_7.o pl_main.o sync.o version.o

sail: $(OBJS)
	cc -f $(OBJS) -lc900 -lm
	mv l.out sail

$(OBJS): externs.h machdep.h pathnames.h
assorted.o dr_1.o dr_2.o dr_3.o dr_4.o dr_5.o dr_main.o: driver.h
pl_1.o pl_2.o pl_3.o pl_4.o pl_5.o pl_6.o pl_7.o pl_main.o: player.h

install: sail
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp sail /usr/games/sail
	touch /usr/games/lib/saillog

clean:
	rm -f sail l.out *.o
