# canfield and cfscores - BSD canfield for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

all: canfield cfscores
	echo canfield ready

canfield: canfield.c pathnames.h
	cc -i -O canfield.c -lc900
	mv l.out canfield

cfscores: cfscores.c pathnames.h
	cc -i -O cfscores.c -lc900
	mv l.out cfscores

install: canfield cfscores
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp canfield /usr/games/canfield
	cp cfscores /usr/games/cfscores
	touch /usr/games/lib/cfscores

clean:
	rm -f canfield cfscores l.out *.o
