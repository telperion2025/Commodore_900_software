/*
 * c_memcpy.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
memcpy(d, s, n)
	char *d, *s;
	int n;
{
	register char *dp, *sp;

	dp = d;
	sp = s;
	while (n-- > 0)
		*dp++ = *sp++;
	return (d);
}

char *
memmove(d, s, n)
	char *d, *s;
	int n;
{
	register char *dp, *sp;

	if (d < s)
		return (memcpy(d, s, n));
	dp = d + n;
	sp = s + n;
	while (n-- > 0)
		*--dp = *--sp;
	return (d);
}
