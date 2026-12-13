/*
 * c_memcmp.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

int
memcmp(a, b, n)
	char *a, *b;
	int n;
{
	register int d;

	for (; n > 0; n--, a++, b++)
		if ((d = (*a & 0377) - (*b & 0377)) != 0)
			return (d);
	return (0);
}

char *
memchr(s, c, n)
	register char *s;
	int c, n;
{
	for (; n > 0; n--, s++)
		if (*s == (char)c)
			return (s);
	return ((char *)0);
}
