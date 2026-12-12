/*
 * c_term.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/*
 * termcap: Coherent 0.7.3 has /etc/termcap but no termcap library.
 * These stand-ins report "no entry", which sends programs such as
 * backgammon to their plain-text mode (curses-based games use libc900
 * curses, which drives the C900 console directly).
 */
short	ospeed;

int
tgetent(bp, name)
	char *bp, *name;
{
	return (-1);
}

int
tgetnum(id)
	char *id;
{
	return (-1);
}

int
tgetflag(id)
	char *id;
{
	return (0);
}

char *
tgetstr(id, area)
	char *id, **area;
{
	return ((char *) 0);
}

char *
tgoto(cm, col, line)
	char *cm;
	int col, line;
{
	return ("");
}

int
tputs(s, n, outc)
	register char *s;
	int n;
	int (*outc)();
{
	if (s != (char *) 0)
		while (*s)
			(*outc)(*s++);
	return (0);
}
