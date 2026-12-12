# backgammon and teachgammon - BSD backgammon for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# The common_source, backgammon and teachgammon directories of the BSD
# tree are flattened into this one. Coherent has no termcap library:
# libc900's stand-ins report no entry, so the board is drawn in the
# plain-text mode.

COMMON=	allow.o board.o check.o fancy.o init.o odds.o one.o save.o \
	subs.o table.o
BGOBJS=	main.o extra.o move.o text.o version.o
TTOBJS=	teach.o data.o ttext1.o ttext2.o tutor.o

all: backgammon teachgammon
	echo backgammon ready

backgammon: $(BGOBJS) $(COMMON)
	cc -i $(BGOBJS) $(COMMON) -lc900
	mv l.out backgammon

teachgammon: $(TTOBJS) $(COMMON)
	cc -i $(TTOBJS) $(COMMON) -lc900
	mv l.out teachgammon

$(COMMON) $(BGOBJS): back.h

teach.o: teach.c back.h tutor.h
	cc -O -c -DTEACHGAMMON_TEXT teach.c
data.o: data.c back.h tutor.h
	cc -O -c -DTEACHGAMMON_TEXT data.c
ttext1.o: ttext1.c back.h tutor.h
	cc -O -c -DTEACHGAMMON_TEXT ttext1.c
ttext2.o: ttext2.c back.h tutor.h
	cc -O -c -DTEACHGAMMON_TEXT ttext2.c
tutor.o: tutor.c back.h tutor.h
	cc -O -c -DTEACHGAMMON_TEXT tutor.c

install: backgammon teachgammon
	-mkdir /usr/games
	cp backgammon /usr/games/backgammon
	cp teachgammon /usr/games/teachgammon

clean:
	rm -f backgammon teachgammon l.out *.o
