# fish - BSD Go Fish for Coherent 0.7.3 on the C900.
# Needs libc900 (../coherent-kit/lib, `make install` there first).
# cc has no -o: the program comes out as l.out.

fish: fish.c pathnames.h
	cc -i -O fish.c -lc900
	mv l.out fish

install: fish
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp fish /usr/games/fish
	cp fish.instr /usr/games/lib/fish.instr

clean:
	rm -f fish l.out *.o
