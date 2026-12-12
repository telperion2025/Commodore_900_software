/*
 * c_random.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/*
 * random(): a 32-bit linear congruential generator (the BSD 4.2
 * "type 0" generator), returning 31 bits taken from the high halves of
 * two steps. All arithmetic is long:
 * int is 16 bits on the C900.
 */
static	long	rand_state = 1L;

long
random()
{
	long hi, lo;

	/* the low bits of an LCG repeat with a short period (bit n every
	 * 2^(n+1) calls), and games take random() % small: trek placed its
	 * galaxy with random() % 8 for x and y and saw only 16 (x, y) pairs,
	 * so its setup never finished. Use the high 16 bits of two steps. */
	rand_state = rand_state * 1103515245L + 12345L;
	hi = (rand_state >> 16) & 0xffffL;
	rand_state = rand_state * 1103515245L + 12345L;
	lo = (rand_state >> 16) & 0x7fffL;
	return ((hi << 15) | lo);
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
