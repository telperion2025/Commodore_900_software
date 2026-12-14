# trek - BSD Star Trek for Coherent 0.7.3 on the C900.
# Needs libc900 (`make install` in ../kit first). cc has no -o.
# trek computes in double: -f for the floating point support, -lm.

OBJS=	abandon.o attack.o autover.o capture.o cgetc.o check_out.o \
	checkcond.o compkl.o computer.o damage.o damaged.o dcrept.o \
	destruct.o dock.o dumpgame.o dumpme.o dumpssradio.o events.o \
	externs.o getcodi.o getpar.o help.o impulse.o initquad.o \
	kill.o klmove.o lose.o lrscan.o main.o move.o nova.o out.o \
	phaser.o play.o ram.o ranf.o rest.o schedule.o score.o \
	setup.o setwarp.o shield.o snova.o srscan.o systemname.o \
	torped.o utility.o visual.o warp.o win.o

trek: $(OBJS)
	cc -i -f $(OBJS) -lc900 -lm
	mv l.out trek

$(OBJS): trek.h getpar.h

install: trek
	-mkdir /usr/games
	cp trek /usr/games/trek

clean:
	rm -f trek l.out *.o
