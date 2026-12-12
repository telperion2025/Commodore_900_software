/*
 * c_strcase.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

int
strncasecmp(a, b, n)
	register char *a, *b;
	register int n;
{
	register int ca, cb;

	for (; n > 0; n--, a++, b++) {
		ca = *a & 0377;
		cb = *b & 0377;
		if (isupper(ca))
			ca |= 040;
		if (isupper(cb))
			cb |= 040;
		if (ca != cb)
			return (ca - cb);
		if (ca == 0)
			break;
	}
	return (0);
}

int
strcasecmp(a, b)
	char *a, *b;
{
	return (strncasecmp(a, b, 32767));
}
