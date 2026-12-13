/*
 * c_memset.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
memset(d, c, n)
	char *d;
	int c, n;
{
	register char *dp;

	dp = d;
	while (n-- > 0)
		*dp++ = c;
	return (d);
}
