/*
 * c_strstr.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
strstr(s, t)
	register char *s;
	char *t;
{
	register int n;

	n = strlen(t);
	for (; *s != '\0'; s++)
		if (*s == *t && strncmp(s, t, n) == 0)
			return (s);
	return (n == 0 ? s : (char *)0);
}
