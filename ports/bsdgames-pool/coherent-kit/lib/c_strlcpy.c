/*
 * c_strlcpy.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

int
strlcpy(d, s, n)
	char *d, *s;
	int n;
{
	register int len;

	len = strlen(s);
	if (n > 0) {
		strncpy(d, s, n - 1);
		d[n - 1] = '\0';
	}
	return (len);
}
