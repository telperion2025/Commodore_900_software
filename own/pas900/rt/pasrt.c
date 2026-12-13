/*
 * pasrt.c - the pas900 runtime: text files, write/read, strings,
 * sets, arithmetic helpers.  Compiled once into /usr/lib/libpas.a.
 * MIT licence, (c) 2026 Andrew Christison.
 */
#include "pas.h"

struct pfile ps_in, ps_out;
long ps_x;
short ps_argc;
char **ps_av;
unsigned long ps_seed = 1;
double atof();
char *malloc();

/* ---- errors and exit ---- */
ps_fail(m, a)
char *m, *a;
{
	fflush(stdout);
	fprintf(stderr, "runtime error: %s%s\n", m, a ? a : "");
	exit(2);
}

ps_init(argc, argv)
int argc; char **argv;
{
	ps_argc = argc - 1;
	ps_av = argv;
	ps_in.fp = stdin;
	ps_in.la = -2;
	ps_in.mode = 'r';
	ps_out.fp = stdout;
	ps_out.la = -2;
	ps_out.mode = 'w';
}

ps_exit(code)
int code;
{
	fflush(stdout);
	exit(code);
}

/* ---- memory ---- */
ps_zero(p, n)
char *p; int n;
{
	while (n-- > 0) *p++ = 0;
}

ps_move(d, s, n)
char *d, *s; int n;
{
	if (d < s)
		while (n-- > 0) *d++ = *s++;
	else {
		d += n;
		s += n;
		while (n-- > 0) *--d = *--s;
	}
}

char *ps_new(n)
int n;
{
	char *p;
	p = malloc(n);
	if (!p) ps_fail("out of memory", (char *)0);
	ps_zero(p, n);
	return p;
}

ps_free(p)
char *p;
{
	if (p) free(p);
}

/* ---- arithmetic ---- */
ps_mod(a, b)
int a, b;
{
	if (b == 0) ps_fail("division by zero", (char *)0);
	return a - (a / b) * b;
}

long ps_lmod(a, b)
long a, b;
{
	if (b == 0) ps_fail("division by zero", (char *)0);
	return a - (a / b) * b;
}

ps_shr(a, n)
int a, n;
{
	return (int)((((long)a) & 0xFFFFL) >> n);
}

long ps_lshr(a, n)
long a; int n;
{
	return (long)(((unsigned long)a) >> n);
}

ps_iabs(a) int a; { return a < 0 ? -a : a; }
long ps_labs(a) long a; { return a < 0 ? -a : a; }
double ps_rabs(a) double a; { return a < 0 ? -a : a; }
ps_isqr(a) int a; { return a * a; }
long ps_lsqr(a) long a; { return a * a; }
double ps_rsqr(a) double a; { return a * a; }
long ps_trunc(x) double x; { return (long)x; }

long ps_round(x)
double x;
{
	return x >= 0 ? (long)(x + 0.5) : -(long)(-x + 0.5);
}

double ps_int(x)
double x;
{
	return (double)(long)x;
}

double ps_frac(x)
double x;
{
	return x - (double)(long)x;
}

/* 32-bit LCG; random(n) is 0..n-1 */
long ps_random(n)
long n;
{
	long r;
	if (n <= 0) return 0;
	ps_seed = ps_seed * 1103515245L + 12345L;
	r = (ps_seed >> 16) & 0x7FFFL;
	ps_seed = ps_seed * 1103515245L + 12345L;
	r = (r << 15) | ((ps_seed >> 16) & 0x7FFFL);
	return r % n;
}

double ps_rrandom()
{
	return (double)ps_random(1000000000L) / 1000000000.0;
}

ps_randomize()
{
	long t;
	time(&t);
	ps_seed = t;
}

/* ---- strings: [0] = length ---- */
#define NTMP 24
unsigned char ps_tmp[NTMP][256];
int ps_tnext;

unsigned char *ps_t()
{
	unsigned char *p;
	p = ps_tmp[ps_tnext];
	ps_tnext = (ps_tnext + 1) % NTMP;
	p[0] = 0;
	return p;
}

ps_sassign(d, cap, s)
unsigned char *d, *s; int cap;
{
	int n, i;
	n = s[0];
	if (n > cap) n = cap;
	if (d != s)
		for (i = 1; i <= n; i++) d[i] = s[i];
	d[0] = n;
}

unsigned char *ps_sret(s)
unsigned char *s;
{
	unsigned char *t;
	t = ps_t();
	ps_sassign(t, 255, s);
	return t;
}

ps_scmp(a, b)
unsigned char *a, *b;
{
	int i, n;
	n = a[0] < b[0] ? a[0] : b[0];
	for (i = 1; i <= n; i++)
		if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
	return a[0] == b[0] ? 0 : a[0] < b[0] ? -1 : 1;
}

unsigned char *ps_cat(a, b)
unsigned char *a, *b;
{
	unsigned char *t;
	int i, n;
	t = ps_t();
	n = 0;
	for (i = 1; i <= a[0] && n < 255; i++) t[++n] = a[i];
	for (i = 1; i <= b[0] && n < 255; i++) t[++n] = b[i];
	t[0] = n;
	return t;
}

unsigned char *ps_chs(c)
int c;
{
	unsigned char *t;
	t = ps_t();
	t[0] = 1;
	t[1] = c;
	return t;
}

unsigned char *ps_copy(s, i, n)
unsigned char *s; int i, n;
{
	unsigned char *t;
	int k;
	t = ps_t();
	if (i < 1) i = 1;
	if (n < 0) n = 0;
	if (i > s[0]) return t;
	if (i + n - 1 > s[0]) n = s[0] - i + 1;
	for (k = 0; k < n; k++) t[k + 1] = s[i + k];
	t[0] = n;
	return t;
}

ps_pos(sub, s)
unsigned char *sub, *s;
{
	int i, j;
	if (sub[0] == 0) return 0;
	for (i = 1; i + sub[0] - 1 <= s[0]; i++) {
		for (j = 1; j <= sub[0]; j++)
			if (s[i + j - 1] != sub[j]) break;
		if (j > sub[0]) return i;
	}
	return 0;
}

ps_upc(c)
int c;
{
	c &= 255;
	return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

unsigned char *ps_upstr(s)
unsigned char *s;
{
	unsigned char *t;
	int i;
	t = ps_t();
	for (i = 1; i <= s[0]; i++) t[i] = ps_upc(s[i]);
	t[0] = s[0];
	return t;
}

ps_delete(s, i, n)
unsigned char *s; int i, n;
{
	int k;
	if (i < 1 || i > s[0] || n <= 0) return;
	if (i + n - 1 > s[0]) n = s[0] - i + 1;
	for (k = i; k + n <= s[0]; k++) s[k] = s[k + n];
	s[0] -= n;
}

ps_insert(src, s, cap, i)
unsigned char *src, *s; int cap, i;
{
	unsigned char t[256];
	int k, n, len;
	if (i < 1) i = 1;
	if (i > s[0] + 1) i = s[0] + 1;
	n = 0;
	for (k = 1; k < i; k++) t[++n] = s[k];
	for (k = 1; k <= src[0] && n < 255; k++) t[++n] = src[k];
	for (k = i; k <= s[0] && n < 255; k++) t[++n] = s[k];
	t[0] = n;
	ps_sassign(s, cap, t);
}

/* C string <-> Pascal string */
ps_tocstr(d, s, max)
char *d; unsigned char *s; int max;
{
	int i, n;
	n = s[0];
	if (n > max - 1) n = max - 1;
	for (i = 0; i < n; i++) d[i] = s[i + 1];
	d[n] = 0;
}

unsigned char *ps_fromc(c)
char *c;
{
	unsigned char *t;
	int n;
	t = ps_t();
	for (n = 0; c[n] && n < 255; n++) t[n + 1] = c[n];
	t[0] = n;
	return t;
}

unsigned char *ps_argv(i)
int i;
{
	if (i < 0 || i > ps_argc) return ps_t();
	return ps_fromc(ps_av[i]);
}

/* number formatting: pad to width w on the left */
unsigned char *ps_padded(buf, w)
char *buf; int w;
{
	unsigned char *t;
	int n, k, i;
	t = ps_t();
	n = strlen(buf);
	k = 0;
	if (w > 255) w = 255;
	for (i = n; i < w; i++) t[++k] = ' ';
	for (i = 0; i < n && k < 255; i++) t[++k] = buf[i];
	t[0] = k;
	return t;
}

unsigned char *ps_itostr(v, w)
long v; int w;
{
	char buf[16];
	sprintf(buf, "%ld", v);
	return ps_padded(buf, w);
}

/* reals: d < 0 means floating-point (E) notation */
ps_fmtreal(buf, x, w, d)
char *buf; double x; int w, d;
{
	int n, i;
	char *p;
	if (d >= 0) {
		if (d > 20) d = 20;
		sprintf(buf, "%.*f", d, x);
		/* no "-0.000": a negative zero (or a tiny negative) prints as 0 */
		if (buf[0] == '-') {
			for (p = buf + 1; *p == '0' || *p == '.'; p++)
				;
			if (!*p)
				for (p = buf; *p; p++) p[0] = p[1];
		}
		return;
	}
	n = w <= 0 ? 10 : w - 7;
	if (n < 1) n = 1;
	if (n > 15) n = 15;
	sprintf(buf, "% .*e", n, x);
	for (p = buf; *p; p++)
		if (*p == 'e') *p = 'E';
}

unsigned char *ps_rtostr(x, w, d)
double x; int w, d;
{
	char buf[64];
	ps_fmtreal(buf, x, w, d);
	return ps_padded(buf, w);
}

/* val: number from string, code = position of the first bad char */
long ps_lval(s, code)
unsigned char *s; short *code;
{
	int i, neg, any;
	long v;
	i = 1;
	while (i <= s[0] && s[i] == ' ') i++;
	neg = 0;
	if (i <= s[0] && (s[i] == '-' || s[i] == '+')) {
		neg = s[i] == '-';
		i++;
	}
	v = 0;
	any = 0;
	while (i <= s[0] && s[i] >= '0' && s[i] <= '9') {
		v = v * 10 + s[i] - '0';
		i++;
		any = 1;
	}
	*code = (!any) ? (i > s[0] ? s[0] + 1 : i) : (i <= s[0] ? i : 0);
	return neg ? -v : v;
}

double ps_rval(s, code)
unsigned char *s; short *code;
{
	char buf[64];
	int i, j, any;
	ps_tocstr(buf, s, 64);
	i = 0;
	while (buf[i] == ' ') i++;
	j = i;
	if (buf[j] == '-' || buf[j] == '+') j++;
	any = 0;
	while (buf[j] >= '0' && buf[j] <= '9') j++, any = 1;
	if (buf[j] == '.') {
		j++;
		while (buf[j] >= '0' && buf[j] <= '9') j++, any = 1;
	}
	if (any && (buf[j] == 'e' || buf[j] == 'E')) {
		j++;
		if (buf[j] == '-' || buf[j] == '+') j++;
		while (buf[j] >= '0' && buf[j] <= '9') j++;
	}
	*code = (!any) ? j + 1 : (buf[j] ? j + 1 : 0);
	if (*code) return 0.0;
	return atof(buf + i);
}

/* ---- text files ---- */
ps_assign(f, name)
struct pfile *f; unsigned char *name;
{
	ps_tocstr(f->name, name, 64);
}

ps_open(f, mode)
struct pfile *f; char *mode;
{
	if (f->mode && f->fp && f->fp != stdin && f->fp != stdout) fclose(f->fp);
	f->fp = fopen(f->name, mode);
	if (!f->fp) ps_fail("cannot open ", f->name);
	f->la = -2;
	f->mode = mode[0] == 'r' ? 'r' : 'w';
}

ps_reset(f) struct pfile *f; { ps_open(f, "r"); }
ps_rewrite(f) struct pfile *f; { ps_open(f, "w"); }
ps_append(f) struct pfile *f; { ps_open(f, "a"); }

ps_close(f)
struct pfile *f;
{
	if (f->mode && f->fp && f->fp != stdin && f->fp != stdout) fclose(f->fp);
	f->mode = 0;
	f->fp = 0;
}

FILE *ps_wf(f)
struct pfile *f;
{
	if (f->mode != 'w' || !f->fp) ps_fail("file not open for writing ", f->name);
	return f->fp;
}

ps_spaces(fp, n)
FILE *fp; int n;
{
	while (n-- > 0) putc(' ', fp);
}

ps_wstr(f, s, w)
struct pfile *f; unsigned char *s; int w;
{
	FILE *fp;
	int i;
	fp = ps_wf(f);
	ps_spaces(fp, w - s[0]);
	for (i = 1; i <= s[0]; i++) putc(s[i], fp);
}

ps_wcs(f, s, w)
struct pfile *f; char *s; int w;
{
	FILE *fp;
	fp = ps_wf(f);
	ps_spaces(fp, w - strlen(s));
	fputs(s, fp);
}

ps_wint(f, v, w)
struct pfile *f; long v; int w;
{
	char buf[16];
	sprintf(buf, "%ld", v);
	ps_wcs(f, buf, w);
}

ps_wchar(f, c, w)
struct pfile *f; int c, w;
{
	FILE *fp;
	fp = ps_wf(f);
	ps_spaces(fp, w - 1);
	putc(c, fp);
}

ps_wbool(f, b, w)
struct pfile *f; int b, w;
{
	ps_wcs(f, b ? "TRUE" : "FALSE", w);
}

ps_wreal(f, x, w, d)
struct pfile *f; double x; int w, d;
{
	char buf[64];
	ps_fmtreal(buf, x, w, d);
	ps_wcs(f, buf, w);
}

ps_wln(f)
struct pfile *f;
{
	putc('\n', ps_wf(f));
}

/* reading: one character of look-ahead per file */
ps_peek(f)
struct pfile *f;
{
	if (f->mode != 'r' || !f->fp) ps_fail("file not open for reading ", f->name);
	if (f->la == -2) {
		if (f == &ps_in) fflush(stdout);
		f->la = getc(f->fp);
	}
	return f->la;
}

ps_getc(f)
struct pfile *f;
{
	int c;
	c = ps_peek(f);
	if (c != EOF) f->la = -2;
	return c;
}

ps_eof(f)
struct pfile *f;
{
	return ps_peek(f) == EOF;
}

ps_eoln(f)
struct pfile *f;
{
	int c;
	c = ps_peek(f);
	return c == '\n' || c == EOF;
}

ps_skipws(f)
struct pfile *f;
{
	int c;
	for (;;) {
		c = ps_peek(f);
		if (c == ' ' || c == '\t' || c == '\n' || c == '\r') ps_getc(f);
		else return;
	}
}

long ps_rlong(f)
struct pfile *f;
{
	int c, neg, any;
	long v;
	ps_skipws(f);
	neg = 0;
	c = ps_peek(f);
	if (c == '-' || c == '+') {
		neg = c == '-';
		ps_getc(f);
	}
	v = 0;
	any = 0;
	while ((c = ps_peek(f)) >= '0' && c <= '9') {
		v = v * 10 + c - '0';
		ps_getc(f);
		any = 1;
	}
	if (!any) ps_fail("number expected in input", (char *)0);
	return neg ? -v : v;
}

ps_rint(f)
struct pfile *f;
{
	return (int)ps_rlong(f);
}

double ps_rreal(f)
struct pfile *f;
{
	char buf[64];
	int n, c;
	ps_skipws(f);
	n = 0;
	for (;;) {
		c = ps_peek(f);
		if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' ||
		    c == 'e' || c == 'E') {
			if (n < 62) buf[n++] = c;
			ps_getc(f);
		} else
			break;
	}
	buf[n] = 0;
	if (n == 0) ps_fail("number expected in input", (char *)0);
	return atof(buf);
}

ps_rchar(f)
struct pfile *f;
{
	int c;
	c = ps_getc(f);
	if (c == '\n' || c == EOF) return ' ';
	return c;
}

ps_rstr(f, s, cap)
struct pfile *f; unsigned char *s; int cap;
{
	int c, n;
	n = 0;
	for (;;) {
		c = ps_peek(f);
		if (c == '\n' || c == EOF) break;
		ps_getc(f);
		if (c == '\r') continue;
		if (n < cap) s[++n] = c;
	}
	s[0] = n;
}

ps_rln(f)
struct pfile *f;
{
	int c;
	for (;;) {
		c = ps_getc(f);
		if (c == '\n' || c == EOF) return;
	}
}

/* ---- sets ---- */
struct pset ps_sempty()
{
	struct pset s;
	int i;
	for (i = 0; i < 32; i++) s.b[i] = 0;
	return s;
}

struct pset ps_sadd(s, v)
struct pset s; int v;
{
	if (v >= 0 && v < 256) s.b[v >> 3] |= 1 << (v & 7);
	return s;
}

struct pset ps_srange(s, a, b)
struct pset s; int a, b;
{
	int v;
	for (v = a; v <= b; v++)
		if (v >= 0 && v < 256) s.b[v >> 3] |= 1 << (v & 7);
	return s;
}

struct pset ps_sunion(a, b)
struct pset a, b;
{
	int i;
	for (i = 0; i < 32; i++) a.b[i] |= b.b[i];
	return a;
}

struct pset ps_sdiff(a, b)
struct pset a, b;
{
	int i;
	for (i = 0; i < 32; i++) a.b[i] &= ~b.b[i];
	return a;
}

struct pset ps_sinter(a, b)
struct pset a, b;
{
	int i;
	for (i = 0; i < 32; i++) a.b[i] &= b.b[i];
	return a;
}

ps_inset(v, s)
int v; struct pset s;
{
	if (v < 0 || v > 255) return 0;
	return (s.b[v >> 3] >> (v & 7)) & 1;
}

ps_seq(a, b)
struct pset a, b;
{
	int i;
	for (i = 0; i < 32; i++)
		if (a.b[i] != b.b[i]) return 0;
	return 1;
}

ps_sle(a, b)
struct pset a, b;
{
	int i;
	for (i = 0; i < 32; i++)
		if (a.b[i] & ~b.b[i]) return 0;
	return 1;
}
