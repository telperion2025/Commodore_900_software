/*
 * c_strtol.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

long
strtol(s, ep, base)
	char *s, **ep;
	int base;
{
	register char *p;
	register int d;
	long v;
	int neg;

	p = s;
	while (isspace(*p))
		p++;
	neg = 0;
	if (*p == '-' || *p == '+')
		neg = (*p++ == '-');
	if ((base == 0 || base == 16) && p[0] == '0' &&
	    (p[1] == 'x' || p[1] == 'X')) {
		p += 2;
		base = 16;
	} else if (base == 0)
		base = (*p == '0') ? 8 : 10;
	v = 0L;
	for (;; p++) {
		if (isdigit(*p))
			d = *p - '0';
		else if (*p >= 'a' && *p <= 'z')
			d = *p - 'a' + 10;
		else if (*p >= 'A' && *p <= 'Z')
			d = *p - 'A' + 10;
		else
			break;
		if (d >= base)
			break;
		v = v * base + d;
	}
	if (ep != (char **)0)
		*ep = p;
	return (neg ? -v : v);
}
