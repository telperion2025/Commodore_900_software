/*
 * c_strspn.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
strpbrk(s, set)
	register char *s;
	char *set;
{
	for (; *s != '\0'; s++)
		if (strchr(set, *s) != (char *)0)
			return (s);
	return ((char *)0);
}

int
strspn(s, set)
	char *s, *set;
{
	register char *p;

	for (p = s; *p != '\0' && strchr(set, *p) != (char *)0; p++)
		;
	return (p - s);
}

int
strcspn(s, set)
	char *s, *set;
{
	register char *p;

	for (p = s; *p != '\0' && strchr(set, *p) == (char *)0; p++)
		;
	return (p - s);
}
