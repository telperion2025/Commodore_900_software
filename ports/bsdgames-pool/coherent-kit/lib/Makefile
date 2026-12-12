# libc900 - BSD compatibility library for Coherent 0.7.3 on the C900.
# `make install` puts c900.h and curses.h in /usr/include and libc900.a
# in /usr/lib, where `cc ... -lc900` finds it. The headers go in first:
# curses.c includes <c900.h>.

# the compat routines are split by group (c_*.c) so that a game links
# only what it calls: a program's text is 64K
COMPAT = c_bcopy.o c_err.o c_fgetln.o c_getopt.o c_host.o c_memcmp.o \
	c_memcpy.o c_memset.o c_prog.o c_random.o c_snprnt.o c_strcase.o \
	c_strchr.o c_strdup.o c_strerr.o c_strlcpy.o c_strspn.o c_strstr.o \
	c_strtok.o c_strtol.o c_term.o c_usleep.o
OBJS = $(COMPAT) curses.o

all: hdrs libc900.a tmo
	echo libc900 ready

tmo: tmo.c
	cc -O tmo.c
	mv l.out tmo

hdrs:
	cp c900.h curses.h /usr/include

libc900.a: $(OBJS)
	rm -f libc900.a
	ar rc libc900.a $(OBJS)
	ranlib libc900.a

$(COMPAT): c900.h
curses.o: curses.c curses.h c900.h

install: all
	cp libc900.a /usr/lib/libc900.a
	cp tmo /bin/tmo

clean:
	rm -f $(OBJS) libc900.a tmo l.out
