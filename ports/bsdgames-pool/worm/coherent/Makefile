# worm - BSD worm for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

worm: worm.c
	cc -i -O worm.c -lc900
	mv l.out worm

install: worm
	-mkdir /usr/games
	cp worm /usr/games/worm

clean:
	rm -f worm l.out *.o
