# robots - BSD robots for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

OBJS=	extern.o flush_in.o init_field.o main.o make_level.o move.o \
	move_robs.o play_level.o query.o rnd_pos.o score.o

robots: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out robots

$(OBJS): robots.h pathnames.h

install: robots
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp robots /usr/games/robots
	touch /usr/games/lib/robots_roll

clean:
	rm -f robots l.out *.o
