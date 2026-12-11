/*
 * compat.c - BSD library routines missing from Coherent 0.7.3's libc.
 * Part of libc900.a (C900 software campaign, BSD games for Coherent).
 * K&R C throughout: Coherent cc has no prototypes. int is 16 bits.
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

char *
strdup(s)
	char *s;
{
	register char *p;

	p = malloc(strlen(s) + 1);
	if (p != (char *)0)
		strcpy(p, s);
	return (p);
}

char *
strstr(s, t)
	register char *s;
	char *t;
{
	register int n;

	n = strlen(t);
	for (; *s != '\0'; s++)
		if (*s == *t && strncmp(s, t, n) == 0)
			return (s);
	return (n == 0 ? s : (char *)0);
}

char *
strpbrk(s, set)
	register char *s;
	char *set;
{
	for (; *s != '\0'; s++)
		if (strchr(set, *s) != (char *)0)
			return (s);
	return ((char *)0);
}

int
strspn(s, set)
	char *s, *set;
{
	register char *p;

	for (p = s; *p != '\0' && strchr(set, *p) != (char *)0; p++)
		;
	return (p - s);
}

int
strcspn(s, set)
	char *s, *set;
{
	register char *p;

	for (p = s; *p != '\0' && strchr(set, *p) == (char *)0; p++)
		;
	return (p - s);
}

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

int
strncasecmp(a, b, n)
	register char *a, *b;
	register int n;
{
	register int ca, cb;

	for (; n > 0; n--, a++, b++) {
		ca = *a & 0377;
		cb = *b & 0377;
		if (isupper(ca))
			ca |= 040;
		if (isupper(cb))
			cb |= 040;
		if (ca != cb)
			return (ca - cb);
		if (ca == 0)
			break;
	}
	return (0);
}

int
strcasecmp(a, b)
	char *a, *b;
{
	return (strncasecmp(a, b, 32767));
}

int
strlcpy(d, s, n)
	char *d, *s;
	int n;
{
	register int len;

	len = strlen(s);
	if (n > 0) {
		strncpy(d, s, n - 1);
		d[n - 1] = '\0';
	}
	return (len);
}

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

char *
memcpy(d, s, n)
	char *d, *s;
	int n;
{
	register char *dp, *sp;

	dp = d;
	sp = s;
	while (n-- > 0)
		*dp++ = *sp++;
	return (d);
}

char *
memmove(d, s, n)
	char *d, *s;
	int n;
{
	register char *dp, *sp;

	if (d < s)
		return (memcpy(d, s, n));
	dp = d + n;
	sp = s + n;
	while (n-- > 0)
		*--dp = *--sp;
	return (d);
}

char *
memset(d, c, n)
	char *d;
	int c, n;
{
	register char *dp;

	dp = d;
	while (n-- > 0)
		*dp++ = c;
	return (d);
}

int
memcmp(a, b, n)
	char *a, *b;
	int n;
{
	register int d;

	for (; n > 0; n--, a++, b++)
		if ((d = (*a & 0377) - (*b & 0377)) != 0)
			return (d);
	return (0);
}

char *
memchr(s, c, n)
	register char *s;
	int c, n;
{
	for (; n > 0; n--, s++)
		if (*s == (char)c)
			return (s);
	return ((char *)0);
}

void
bcopy(s, d, n)
	char *s, *d;
	int n;
{
	memmove(d, s, n);
}

void
bzero(d, n)
	char *d;
	int n;
{
	memset(d, 0, n);
}

/*
 * random(): a 32-bit linear congruential generator (the BSD 4.2
 * "type 0" generator), returning 31 bits. All arithmetic is long:
 * int is 16 bits on the C900.
 */
static	long	rand_state = 1L;

long
random()
{
	rand_state = rand_state * 1103515245L + 12345L;
	return ((rand_state >> 1) & 0x7fffffffL);
}

void
srandom(seed)
	unsigned seed;
{
	rand_state = (long)seed;
}

void
srandomdev()
{
	long t;

	time(&t);
	rand_state = t ^ ((long)getpid() << 16);
}

/* getopt(3), from the classic public-domain AT&T version */
char	*optarg;
int	optind = 1;
int	opterr = 1;
int	optopt;

int
getopt(argc, argv, opts)
	int argc;
	char **argv;
	char *opts;
{
	static int sp = 1;
	register int c;
	register char *cp;

	if (sp == 1) {
		if (optind >= argc || argv[optind][0] != '-' ||
		    argv[optind][1] == '\0')
			return (-1);
		if (strcmp(argv[optind], "--") == 0) {
			optind++;
			return (-1);
		}
	}
	optopt = c = argv[optind][sp];
	if (c == ':' || (cp = strchr(opts, c)) == (char *)0) {
		if (opterr)
			fprintf(stderr, "%s: illegal option -- %c\n",
			    argv[0], c);
		if (argv[optind][++sp] == '\0') {
			optind++;
			sp = 1;
		}
		return ('?');
	}
	if (*++cp == ':') {
		if (argv[optind][sp + 1] != '\0')
			optarg = &argv[optind++][sp + 1];
		else if (++optind >= argc) {
			if (opterr)
				fprintf(stderr,
				    "%s: option requires an argument -- %c\n",
				    argv[0], c);
			sp = 1;
			return ('?');
		} else
			optarg = argv[optind++];
		sp = 1;
	} else {
		if (argv[optind][++sp] == '\0') {
			sp = 1;
			optind++;
		}
		optarg = (char *)0;
	}
	return (c);
}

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

int
gethostname(buf, n)
	char *buf;
	int n;
{
	strlcpy(buf, "c900", n);
	return (0);
}

int
usleep(us)
	long us;
{
	struct timeb t0, t;
	long ms, el;

	/* whole seconds with sleep(), the rest by watching ftime() (the
	   clock ticks at the kernel's HZ, so this is good to a tick) */
	if (us >= 1000000L) {
		sleep((unsigned)(us / 1000000L));
		us %= 1000000L;
	}
	ms = us / 1000L;
	if (ms <= 0)
		return (0);
	ftime(&t0);
	do {
		ftime(&t);
		el = (t.time - t0.time) * 1000L + (long)t.millitm - (long)t0.millitm;
	} while (el >= 0 && el < ms);
	return (0);
}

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
	fprintf(stderr, "%s: ", progname);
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
