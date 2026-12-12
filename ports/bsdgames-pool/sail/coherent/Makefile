# sail - BSD Sail (Wooden Ships & Iron Men) for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# The player forks and runs saildriver for each game; `sail -s` lists the log.
# -f at link: floating point support (the score log uses float).

# Two programs: sail (player and log lister) and saildriver, which the
# player starts for each game - one program was 71K of text, over the 64K
# Coherent runs.
COMMON=	assorted.o game.o globals.o main.o misc.o parties.o sync.o version.o
PLOBJS=	lo_main.o pl_1.o pl_2.o pl_3.o pl_4.o pl_5.o pl_6.o pl_7.o \
	pl_main.o pl_drv.o
DROBJS=	dr_1.o dr_2.o dr_3.o dr_4.o dr_5.o dr_main.o dr_stub.o
OBJS=	$(COMMON) $(PLOBJS) $(DROBJS)

all: sail saildriver
	size sail saildriver

sail: $(COMMON) $(PLOBJS)
	cc -i -f $(COMMON) $(PLOBJS) -lc900 -lm
	mv l.out sail

saildriver: $(COMMON) $(DROBJS)
	cc -i -f $(COMMON) $(DROBJS) -lc900 -lm
	mv l.out saildriver

$(OBJS): externs.h machdep.h pathnames.h
assorted.o dr_1.o dr_2.o dr_3.o dr_4.o dr_5.o dr_main.o: driver.h
pl_1.o pl_2.o pl_3.o pl_4.o pl_5.o pl_6.o pl_7.o pl_main.o pl_drv.o: player.h

install: sail saildriver
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp sail /usr/games/sail
	cp saildriver /usr/games/saildriver
	touch /usr/games/lib/saillog

clean:
	rm -f sail saildriver l.out *.o
