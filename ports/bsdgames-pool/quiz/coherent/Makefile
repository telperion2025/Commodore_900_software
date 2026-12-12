# quiz - BSD quiz for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

quiz: quiz.c rxp.c quiz.h pathnames.h
	cc -i -O quiz.c rxp.c -lc900
	mv l.out quiz

install: quiz
	-mkdir /usr/games
	-mkdir /usr/games/lib
	-mkdir /usr/games/lib/quiz.db
	cp datfiles/* /usr/games/lib/quiz.db
	cp index /usr/games/lib/quiz.db/index
	cp quiz /usr/games/quiz

clean:
	rm -f quiz l.out *.o
