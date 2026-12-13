/*
 * c_prog.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

static	char	*progname = "game";

char *
getprogname()
{
	return (progname);
}

void
setprogname(s)
	char *s;
{
	char *p;

	p = strrchr(s, '/');
	progname = (p != (char *)0) ? p + 1 : s;
}
