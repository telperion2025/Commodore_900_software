/*
 * c_strdup.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
strdup(s)
	char *s;
{
	register char *p;

	p = malloc(strlen(s) + 1);
	if (p != (char *)0)
		strcpy(p, s);
	return (p);
}
