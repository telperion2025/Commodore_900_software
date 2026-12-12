# snake and snscore - BSD snake for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# snake uses sqrt(): -lm, and -f for the floating point support.

all: snake snscore
	echo snake ready

snake: snake.c pathnames.h
	cc -i -f -O snake.c -lc900 -lm
	mv l.out snake

snscore: snscore.c pathnames.h
	cc -i -O snscore.c -lc900
	mv l.out snscore

install: snake snscore
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp snake /usr/games/snake
	cp snscore /usr/games/snscore
	touch /usr/games/lib/snake.log

clean:
	rm -f snake snscore l.out *.o
