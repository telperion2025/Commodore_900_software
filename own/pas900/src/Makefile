# pas900 on Coherent: make, then make install.  Coherent cc writes l.out.
# The sources of the runtime (../rt) are copied next to these for the
# in-Coherent build.
OBJS = pclex.o pcexpr.o pcstmt.o

all: pc libpas.a

pc: $(OBJS)
	cc -i $(OBJS)
	mv l.out pc

pclex.o: pclex.c pc.h
	cc -c -O pclex.c
pcexpr.o: pcexpr.c pc.h
	cc -c -O pcexpr.c
pcstmt.o: pcstmt.c pc.h
	cc -c -O pcstmt.c

libpas.a: pasrt.c pas.h
	cc -c -O pasrt.c
	rm -f libpas.a
	ar r libpas.a pasrt.o
	ranlib libpas.a

install: pc libpas.a
	cp pc /usr/bin/pc
	cp libpas.a /usr/lib/libpas.a
	cp pas.h /usr/include/pas.h
