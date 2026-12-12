/*
 * c_strchr.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
strchr(s, c)
	register char *s;
	int c;
{
	for (;; s++) {
		if (*s == (char)c)
			return (s);
		if (*s == '\0')
			return ((char *)0);
	}
}

char *
strrchr(s, c)
	register char *s;
	int c;
{
	register char *r;

	r = (char *)0;
	for (;; s++) {
		if (*s == (char)c)
			r = s;
		if (*s == '\0')
			return (r);
	}
}
