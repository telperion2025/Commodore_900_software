# hangman - BSD hangman for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# The word list is built from the pool's own texts (quiz data, man pages,
# battlestar/trek strings): lowercase words of 6-12 letters.

OBJS=	endgame.o extern.o getguess.o getword.o main.o playgame.o \
	prdata.o prman.o prword.o setup.o

hangman: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out hangman

$(OBJS): hangman.h pathnames.h

install: hangman
	-mkdir /usr/games
	-mkdir /usr/games/lib
	cp words /usr/games/lib/words
	cp hangman /usr/games/hangman

clean:
	rm -f hangman l.out *.o
