# Coherent make probe: variables and explicit rules only
CFLAGS = -O
OBJS = lmain.o

mtest: $(OBJS)
	cc $(OBJS) -lpt
	mv l.out mtest

lmain.o: lmain.c
	cc $(CFLAGS) -c lmain.c
