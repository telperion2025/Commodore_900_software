/*
 * c_fgetln.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

char *
fgetln(fp, lenp)
	FILE *fp;
	int *lenp;
{
	static char buf[512];
	register int c, n;

	n = 0;
	while (n < (int)sizeof(buf) - 1 && (c = getc(fp)) != EOF) {
		buf[n++] = c;
		if (c == '\n')
			break;
	}
	*lenp = n;
	return (n == 0 ? (char *)0 : buf);
}
