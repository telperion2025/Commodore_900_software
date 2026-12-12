/*
 * c_strtok.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
strsep(sp, delim)
	char **sp;
	char *delim;
{
	register char *s, *tok;

	if ((s = *sp) == (char *)0)
		return ((char *)0);
	tok = s;
	for (; *s != '\0'; s++)
		if (strchr(delim, *s) != (char *)0) {
			*s++ = '\0';
			*sp = s;
			return (tok);
		}
	*sp = (char *)0;
	return (tok);
}

char *
strtok(s, delim)
	char *s, *delim;
{
	static char *last;
	register char *tok;

	if (s == (char *)0)
		s = last;
	if (s == (char *)0)
		return ((char *)0);
	s += strspn(s, delim);
	if (*s == '\0') {
		last = (char *)0;
		return ((char *)0);
	}
	tok = s;
	s += strcspn(s, delim);
	if (*s != '\0')
		*s++ = '\0';
	last = s;
	return (tok);
}
