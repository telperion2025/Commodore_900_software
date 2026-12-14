# mille - BSD Mille Bornes for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.

OBJS=	comp.o end.o extern.o init.o mille.o misc.o move.o print.o \
	roll.o save.o types.o varpush.o

mille: $(OBJS)
	cc -i $(OBJS) -lc900
	mv l.out mille

$(OBJS): mille.h

install: mille
	-mkdir /usr/games
	cp mille /usr/games/mille

clean:
	rm -f mille l.out *.o
