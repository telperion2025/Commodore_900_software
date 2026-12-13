/*
 * c_usleep.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

int
usleep(us)
	long us;
{
	struct timeb t0, t;
	long ms, el;

	/* whole seconds with sleep(), the rest by watching ftime() (the
	   clock ticks at the kernel's HZ, so this is good to a tick) */
	if (us >= 1000000L) {
		sleep((unsigned)(us / 1000000L));
		us %= 1000000L;
	}
	ms = us / 1000L;
	if (ms <= 0)
		return (0);
	ftime(&t0);
	do {
		ftime(&t);
		el = (t.time - t0.time) * 1000L + (long)t.millitm - (long)t0.millitm;
	} while (el >= 0 && el < ms);
	return (0);
}
