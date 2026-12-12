/*
 * c_strerr.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

extern	char	*sys_errlist[];
extern	int	sys_nerr;

char *
strerror(e)
	int e;
{
	static char buf[24];

	if (e >= 0 && e < sys_nerr)
		return (sys_errlist[e]);
	sprintf(buf, "Unknown error %d", e);
	return (buf);
}
