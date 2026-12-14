# zm900 - Z-machine interpreter.  Coherent cc has no -o: it writes l.out.
OBJS = zmain.o zmem.o zops.o zobj.o ztext.o zio.o

zm: $(OBJS)
	cc $(OBJS)
	mv l.out zm

zmain.o: zmain.c zm.h
	cc -c -O zmain.c
zmem.o: zmem.c zm.h
	cc -c -O zmem.c
zops.o: zops.c zm.h
	cc -c -O zops.c
zobj.o: zobj.c zm.h
	cc -c -O zobj.c
ztext.o: ztext.c zm.h
	cc -c -O ztext.c
zio.o: zio.c zm.h
	cc -c -O zio.c
