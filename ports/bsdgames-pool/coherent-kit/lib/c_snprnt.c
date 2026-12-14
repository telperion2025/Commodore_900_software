/*
 * c_snprnt.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/* snprintf without varargs: eight argument words, as printw does */
int
snprintf(buf, n, fmt, a, b, c, d, e, f, g, h)
	char *buf;
	int n;
	char *fmt;
	int a, b, c, d, e, f, g, h;
{
	char tmp[512];
	int len;

	sprintf(tmp, fmt, a, b, c, d, e, f, g, h);
	len = strlen(tmp);
	if (n > 0) {
		strncpy(buf, tmp, n - 1);
		buf[n - 1] = '\0';
	}
	return (len);
}
