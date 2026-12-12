/*
 * c_random.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/*
 * random(): a 32-bit linear congruential generator (the BSD 4.2
 * "type 0" generator), returning 31 bits. All arithmetic is long:
 * int is 16 bits on the C900.
 */
static	long	rand_state = 1L;

long
random()
{
	rand_state = rand_state * 1103515245L + 12345L;
	return ((rand_state >> 1) & 0x7fffffffL);
}

void
srandom(seed)
	unsigned seed;
{
	rand_state = (long)seed;
}

void
srandomdev()
{
	long t;

	time(&t);
	rand_state = t ^ ((long)getpid() << 16);
}
