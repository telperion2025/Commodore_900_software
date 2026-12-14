/*
 * c_bcopy.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

void
bcopy(s, d, n)
	char *s, *d;
	int n;
{
	memmove(d, s, n);
}

void
bzero(d, n)
	char *d;
	int n;
{
	memset(d, 0, n);
}
