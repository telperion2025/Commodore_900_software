# Coherent make probe: variables, suffix rules
CFLAGS = -O
OBJS = lmain.o

mtest: $(OBJS)
	cc $(OBJS) -L. -lpt
	mv l.out mtest

.c.o:
	cc $(CFLAGS) -c $<
