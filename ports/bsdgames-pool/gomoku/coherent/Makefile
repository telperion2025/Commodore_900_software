# gomoku - BSD gomoku for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

OBJS=	bdinit.o bdisp.o main.o makemove.o pickmove.o stoc.o

gomoku: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out gomoku

$(OBJS): gomoku.h

install: gomoku
	-mkdir /usr/games
	cp gomoku /usr/games/gomoku

clean:
	rm -f gomoku l.out *.o
