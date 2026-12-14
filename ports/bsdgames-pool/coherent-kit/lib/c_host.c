/*
 * c_host.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

int
gethostname(buf, n)
	char *buf;
	int n;
{
	strlcpy(buf, "c900", n);
	return (0);
}
