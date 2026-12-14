/*
 * c_err.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/*
 * err(3) family without variable arguments: the format and up to six
 * following words are handed to fprintf. On the Z8001 every argument
 * slot is at least an int; pointer and long arguments take two of the
 * six slots, so up to three of those fit.
 */
static void
verr(doerr, fmt, a, b, c, d, e, f)
	int doerr;
	char *fmt;
	int a, b, c, d, e, f;
{
	int save;

	save = errno;
	fprintf(stderr, "%s: ", getprogname());
	if (fmt != (char *)0)
		fprintf(stderr, fmt, a, b, c, d, e, f);
	if (doerr) {
		if (fmt != (char *)0)
			fputs(": ", stderr);
		fputs(strerror(save), stderr);
	}
	fputc('\n', stderr);
}

void
err(eval, fmt, a, b, c, d, e, f)
	int eval;
	char *fmt;
	int a, b, c, d, e, f;
{
	verr(1, fmt, a, b, c, d, e, f);
	exit(eval);
}

void
errx(eval, fmt, a, b, c, d, e, f)
	int eval;
	char *fmt;
	int a, b, c, d, e, f;
{
	verr(0, fmt, a, b, c, d, e, f);
	exit(eval);
}

void
warn(fmt, a, b, c, d, e, f)
	char *fmt;
	int a, b, c, d, e, f;
{
	verr(1, fmt, a, b, c, d, e, f);
}

void
warnx(fmt, a, b, c, d, e, f)
	char *fmt;
	int a, b, c, d, e, f;
{
	verr(0, fmt, a, b, c, d, e, f);
}
