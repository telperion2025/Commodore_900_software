/*
 * zio.c - zm900 screen, keyboard and save files.
 *
 * The C900 console understands cursor addressing (ESC [ r ; c H) and
 * delete-line (ESC [ M), but not clear-screen, erase-line or video
 * attributes.  zm900 therefore never lets the terminal scroll by
 * itself: the lower window is scrolled by deleting its top line, which
 * leaves the status line and the upper window in place, and the last
 * screen column is never written.
 *
 * Dumb mode (-d, or when the terminal cannot be put in cbreak mode)
 * writes plain lines and reads plain lines: for pipes and testing.
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"
#ifdef HOST
/* host test build: no sgtty, always dumb unless -DHOSTTTY */
struct sgttyb { int sg_flags; };
#define	TIOCGETP	1
#define	TIOCSETP	2
#define	CBREAK		040
#define	ECHO		010
#define	ioctl(f, r, p)	(-1)
#else
#include <sgtty.h>
#endif

char	*strcat(), *strcpy();

int	scrrows = 25, scrcols = 80;
int	iodumb;
int	iowin;
int	iostr = 1;
int	iobufm = 1;
int	iom3;

static	struct	sgttyb	ttyold, ttynew;
static	int	ttyset;

static	char	obuf[512];	/* terminal output buffer */
static	int	on;

static	char	wbuf[100];	/* the word being buffered */
static	int	wn;

static	int	ustat;		/* 1: v1-3 status line on screen row 1 */
static	int	uh;		/* upper window height */
static	int	lrow, lcol;	/* lower window cursor (row 1-based, col 0) */
static	int	urow, ucol;	/* upper window cursor (1-based) */
static	int	lcount;		/* lines since the last input, for [MORE] */
static	int	width;		/* usable columns: scrcols - 1 */

static	zaddr	s3tab[16];	/* stream 3 tables */
static	int	s3n[16];

/* ------------------------------------------------------- raw output */

static void
oflush()
{
	if (on > 0)
		write(1, obuf, on);
	on = 0;
}

static void
oc(c)
	int c;
{
	if (on >= sizeof obuf)
		oflush();
	obuf[on++] = c;
}

static void
os(s)
	register char *s;
{
	while (*s)
		oc(*s++);
}

static void
onum(n)
	int n;
{
	if (n >= 10)
		onum(n / 10);
	oc('0' + n % 10);
}

/* cursor to screen row R, column C (both 1-based) */
static void
cup(r, c)
	int r, c;
{
	oc(033);
	oc('[');
	onum(r);
	oc(';');
	onum(c);
	oc('H');
}

/* delete screen row R: rows below move up, the last row comes in blank */
static void
dline(r)
	int r;
{
	cup(r, 1);
	oc(033);
	os("[M");
}

static int
top()
{
	return (ustat + uh);
}

/* -------------------------------------------------------- keyboard */

static int
getk()
{
	char c;

	oflush();
	if (read(0, &c, 1) != 1)
		return (-1);
	return (c & 0xFF);
}

/* ---------------------------------------------------- lower window */

static void
lnl()
{
	if (iodumb) {
		oc('\n');
		lcol = 0;
		return;
	}
	if (lrow < scrrows)
		lrow++;
	else
		dline(top() + 1);
	cup(lrow, 1);
	lcol = 0;
	if (++lcount >= scrrows - top() - 1) {
		os("[MORE]");
		getk();
		cup(lrow, 1);
		os("      ");
		cup(lrow, 1);
		lcount = 0;
	}
}

static void
lput(c)
	int c;
{
	if (lcol >= width)
		lnl();
	oc(c);
	lcol++;
}

/* emit the buffered word, wrapping first if it does not fit */
static void
wflush()
{
	int i;

	if (wn == 0)
		return;
	if (lcol > 0 && lcol + wn > width)
		lnl();
	for (i = 0; i < wn; i++)
		lput(wbuf[i]);
	wn = 0;
}

/* -------------------------------------------------------- output API */

void
ioflush()
{
	wflush();
	oflush();
}

void
io3put(c)
	int c;
{
	zaddr t;
	int n;

	t = s3tab[iom3 - 1];
	n = s3n[iom3 - 1];
	zsetb(t + 2L + (long)n, c == '\n' ? 13 : c);
	s3n[iom3 - 1] = n + 1;
}

void
ioputc(c)
	int c;
{
	if (iom3 > 0) {
		io3put(c);
		return;
	}
	if (!iostr)
		return;
	if (iowin == 1 && !iodumb) {		/* upper window: no wrap */
		if (c == '\n') {
			urow++;
			ucol = 1;
			if (urow <= uh)
				cup(ustat + urow, 1);
			return;
		}
		if (ucol <= width) {
			oc(c);
			ucol++;
		}
		return;
	}
	if (iowin == 1)		/* dumb: the upper window is not shown */
		return;
	if (c == '\n') {
		wflush();
		lnl();
		return;
	}
	if (!iobufm) {
		lput(c);
		return;
	}
	if (c == ' ') {
		wflush();
		if (lcol < width)
			lput(' ');
		return;
	}
	if (wn >= sizeof wbuf)
		wflush();
	wbuf[wn++] = c;
}

void
ioputs(s)
	register char *s;
{
	while (*s)
		ioputc(*s++);
}

void
ionum(n)
	long n;
{
	char b[12];
	int i;

	if (n < 0L) {
		ioputc('-');
		n = -n;
	}
	i = 0;
	do {
		b[i++] = '0' + (int)(n % 10L);
		n /= 10L;
	} while (n > 0L);
	while (i > 0)
		ioputc(b[--i]);
}

/* interpreter messages go to the lower window */
void
iomsg(s)
	char *s;
{
	int w;

	w = iowin;
	iowin = 0;
	ioputs(s);
	iowin = w;
}

/* ------------------------------------------------- windows (v3-v5) */

/* clear screen rows A..B by writing spaces */
static void
blank(a, b)
	int a, b;
{
	int r, c;

	for (r = a; r <= b; r++) {
		cup(r, 1);
		for (c = 0; c < width; c++)
			oc(' ');
	}
}

void
iosplit(n)
	int n;
{
	if (iodumb) {
		uh = n;
		return;
	}
	wflush();
	if (n > scrrows - ustat - 1)
		n = scrrows - ustat - 1;
	uh = n;
	if (zver == 3 && n > 0)
		blank(ustat + 1, ustat + n);
	if (lrow <= top()) {
		lrow = top() + 1;
		lcol = 0;
	}
	if (iowin == 0)
		cup(lrow, lcol + 1);
	if (urow > uh) {
		urow = 1;
		ucol = 1;
	}
}

void
iosetw(w)
	int w;
{
	wflush();
	iowin = (w == 1) ? 1 : 0;
	if (iodumb)
		return;
	if (iowin == 1) {
		urow = 1;
		ucol = 1;
		cup(ustat + 1, 1);
	} else
		cup(lrow, lcol + 1);
}

void
ioerase(w)
	int w;
{
	int r;

	if (iodumb) {
		if (w == -1)
			uh = 0;
		return;
	}
	wflush();
	if (w == -1 || w == -2) {
		if (w == -1)
			uh = 0;
		for (r = 0; r < scrrows; r++)
			dline(ustat + 1);
		lrow = (zver >= 5) ? top() + 1 : scrrows;
		lcol = 0;
		urow = 1;
		ucol = 1;
		if (w == -1)
			iowin = 0;
	} else if (w == 0) {
		for (r = top() + 1; r <= scrrows; r++)
			dline(top() + 1);
		lrow = (zver >= 5) ? top() + 1 : scrrows;
		lcol = 0;
	} else if (w == 1) {
		if (uh > 0)
			blank(ustat + 1, top());
		urow = 1;
		ucol = 1;
	}
	if (iowin == 1)
		cup(ustat + urow, ucol);
	else
		cup(lrow, lcol + 1);
	lcount = 0;
}

void
ioeline()
{
	int c;

	if (iodumb || iowin != 1)
		return;
	for (c = ucol; c <= width; c++)
		oc(' ');
	cup(ustat + urow, ucol);
}

void
iocursor(r, c)
	int r, c;
{
	if (iodumb || iowin != 1)
		return;
	if (r < 1)
		r = 1;
	if (c < 1)
		c = 1;
	if (r > uh)
		r = uh;
	if (c > width)
		c = width;
	urow = r;
	ucol = c;
	cup(ustat + r, c);
}

void
iogetcur(r, c)
	int *r, *c;
{
	if (iowin == 1) {
		*r = urow;
		*c = ucol;
	} else {
		*r = lrow - top();
		*c = lcol + 1;
	}
}

void
iostyle(s)
	int s;
{
	/* the C900 console has no video attributes */
}

/* v1-3 status line */
void
iostat()
{
	char right[40];
	int h, m, i, n, w;
	long sc;
	int savew, savebm, save3;

	if (zver > 3)
		return;
	wflush();
	h = (int)zvar(17);
	m = (int)zvar(18);
	if (zver == 3 && (zgetb((zaddr)H_FLAGS1) & 0x02)) {
		sprintf(right, "Time: %d:%d%d %s", (h + 11) % 12 + 1, m / 10,
		    m % 10, h < 12 ? "am" : "pm");
	} else {
		sc = SX(h);
		sprintf(right, "Score: %ld  Moves: %d", sc, m);
	}
	if (iodumb) {
		oc('[');
		savew = iowin; savebm = iobufm; save3 = iom3;
		iowin = 0; iobufm = 0; iom3 = 0;
		if (zvar(16) != 0)
			tdecod(oname((int)zvar(16)));
		iowin = savew; iobufm = savebm; iom3 = save3;
		os(" | ");
		os(right);
		os("]\n");
		lcol = 0;
		return;
	}
	/* print the room name into row 1 through the upper window path */
	savew = iowin; savebm = iobufm; save3 = iom3;
	iom3 = 0;
	iowin = 1;
	i = urow; n = ucol;
	cup(1, 1);
	oc(' ');
	ucol = 2;
	if (zvar(16) != 0)
			tdecod(oname((int)zvar(16)));
	w = width - (int)strlen(right) - 1;
	while (ucol < w) {
		oc(' ');
		ucol++;
	}
	if (ucol > w)
		cup(1, w);
	os(right);
	ucol = w + strlen(right);
	while (ucol <= width) {
		oc(' ');
		ucol++;
	}
	urow = i; ucol = n;
	iowin = savew; iobufm = savebm; iom3 = save3;
	if (iowin == 1)
		cup(ustat + urow, ucol);
	else
		cup(lrow, lcol + 1);
}

/* ---------------------------------------------------- stream 3 */

void
iostr3(t)
	zaddr t;
{
	if (iom3 >= 16)
		zfatal("output stream 3 nested too deep");
	if (iom3 == 0)
		wflush();
	s3tab[iom3] = t;
	s3n[iom3] = 0;
	iom3++;
}

void
iostr3e()
{
	if (iom3 <= 0)
		return;
	iom3--;
	zsetw(s3tab[iom3], (unsigned)s3n[iom3]);
}

/* ---------------------------------------------------------- input */

/* read a line of at most MAX characters into B; returns its length,
   -1 at end of input.  N0 characters are already in B (and shown). */
static int
rline(b, max, n0)
	char *b;
	int max, n0;
{
	int n, c;

	wflush();
	lcount = 0;
	n = n0;
	if (iodumb) {
		oflush();
		for (;;) {
			c = getk();
			if (c < 0)
				return (n > n0 ? n : -1);
			if (c == '\n' || c == '\r')
				break;
			if (n < max)
				b[n++] = c;
		}
		return (n);
	}
	for (;;) {
		c = getk();
		if (c < 0)
			return (-1);
		if (c == '\n' || c == '\r')
			break;
		if (c == 8 || c == 127) {
			if (n > 0 && lcol > 0) {
				n--;
				lcol--;
				oc(8);
				oc(' ');
				oc(8);
			}
			continue;
		}
		if (c == 025) {		/* ^U: kill the line */
			while (n > 0 && lcol > 0) {
				n--;
				lcol--;
				oc(8);
				oc(' ');
				oc(8);
			}
			continue;
		}
		if (c < 32 || c > 126)
			continue;
		if (n >= max || lcol >= width - 1)
			continue;
		b[n++] = c;
		oc(c);
		lcol++;
	}
	return (n);
}

/* sread / aread */
int
ioread(t, p)
	zaddr t, p;
{
	char b[200];
	int max, n, n0, i, off;

	if (zver <= 3)
		iostat();
	ioflush();
	max = zgetb(t);
	if (zver <= 4)
		max--;
	if (max > 199)
		max = 199;
	if (max < 0)
		max = 0;
	n0 = 0;
	off = (zver <= 4) ? 1 : 2;
	if (zver >= 5) {
		n0 = zgetb(t + 1L);
		if (n0 > max)
			n0 = 0;
		for (i = 0; i < n0; i++)
			b[i] = zgetb(t + 2L + (long)i);
	}
	n = rline(b, max, n0);
	if (n < 0) {			/* end of input: leave */
		zquit = 1;
		n = 0;
	}
	if (iodumb) {			/* show the input in the log */
		for (i = n0; i < n; i++)
			oc(b[i]);
		oc('\n');
		lcol = 0;
	} else
		lnl();
	lcount = 0;
	for (i = 0; i < n; i++)
		zsetb(t + (long)off + (long)i, tlcase(b[i] & 0xFF));
	if (zver <= 4)
		zsetb(t + (long)off + (long)n, 0);
	else
		zsetb(t + 1L, n);
	if (p != 0L)
		ttoken(t, p, 0L, 0);
	return (13);
}

/* read_char */
int
iochar()
{
	int c;

	ioflush();
	lcount = 0;
	c = getk();
	if (c < 0) {
		zquit = 1;
		return (13);
	}
	if (c == '\n' || c == '\r')
		return (13);
	if (c == 127)
		return (8);
	return (c);
}

/* ------------------------------------------------- save / restore */

static char	savname[32];

static int
askname(prompt)
	char *prompt;
{
	char b[40];
	int n, i;

	if (savname[0] == 0) {
		/* story name without its directory and extension, + .sav */
		n = 0;
		for (i = 0; zstory[i]; i++)
			if (zstory[i] == '/')
				n = i + 1;
		for (i = 0; zstory[n] && zstory[n] != '.' && i < 10; i++)
			savname[i] = zstory[n++];
		savname[i] = 0;
		strcat(savname, ".sav");
	}
	iomsg(prompt);
	iomsg(" [");
	iomsg(savname);
	iomsg("]: ");
	n = rline(b, 30, 0);
	if (iodumb) {
		for (i = 0; i < n; i++)
			oc(b[i]);
		oc('\n');
		lcol = 0;
	} else
		lnl();
	if (n < 0)
		return (0);
	if (n > 0) {
		b[n] = 0;
		strcpy(savname, b);
	}
	return (1);
}

static char	magic[] = "ZM9S";

/* the header bytes that identify a story: release, serial, checksum */
static void
storyid(b)
	char *b;
{
	int i;

	for (i = 0; i < 2; i++)
		b[i] = zmem[2 + i];
	for (i = 0; i < 6; i++)
		b[2 + i] = zmem[0x12 + i];
	for (i = 0; i < 2; i++)
		b[8 + i] = zmem[H_CHECKSUM + i];
}

static int
wr(fd, p, n)
	int fd;
	char *p;
	unsigned n;
{
	unsigned k;

	while (n > 0) {
		k = (n > 8192) ? 8192 : n;
		if (write(fd, p, (int)k) != (int)k)
			return (-1);
		p += k;
		n -= k;
	}
	return (0);
}

static int
rd(fd, p, n)
	int fd;
	char *p;
	unsigned n;
{
	unsigned k;

	while (n > 0) {
		k = (n > 8192) ? 8192 : n;
		if (read(fd, p, (int)k) != (int)k)
			return (-1);
		p += k;
		n -= k;
	}
	return (0);
}

int
iosave()
{
	int fd, bad;
	char id[10];
	long v[4];

	if (!askname("Save to file"))
		return (0);
	fd = creat(savname, 0644);
	if (fd < 0) {
		iomsg("Cannot create the save file.\n");
		return (0);
	}
	storyid(id);
	v[0] = zpc;
	v[1] = (long)zsp;
	v[2] = (long)zfp;
	v[3] = (long)zdyn;
	bad = wr(fd, magic, 4) || wr(fd, id, 10) ||
	    wr(fd, (char *)v, sizeof v) ||
	    wr(fd, (char *)zstk, (unsigned)(zsp * sizeof(zword))) ||
	    wr(fd, (char *)zfr, (unsigned)(zfp * sizeof(struct frame))) ||
	    wr(fd, (char *)zmem, zdyn);
	close(fd);
	if (bad) {
		iomsg("Write error: the game was not saved.\n");
		return (0);
	}
	return (1);
}

int
iorest()
{
	int fd, i, keep;
	char id[10], fid[10], m[4];
	long v[4];

	if (!askname("Restore from file"))
		return (0);
	fd = open(savname, 0);
	if (fd < 0) {
		iomsg("Cannot open the save file.\n");
		return (0);
	}
	storyid(id);
	if (rd(fd, m, 4) || rd(fd, fid, 10) || rd(fd, (char *)v, sizeof v))
		goto bad;
	for (i = 0; i < 4; i++)
		if (m[i] != magic[i])
			goto bad;
	for (i = 0; i < 10; i++)
		if (fid[i] != id[i]) {
			close(fd);
			iomsg("That save file is from another story.\n");
			return (0);
		}
	if (v[3] != (long)zdyn || v[1] < 0L || v[1] > (long)STKSIZE ||
	    v[2] < 0L || v[2] > (long)MAXFRAME)
		goto bad;
	keep = zmem[H_FLAGS2 + 1] & 0x03;
	zsp = (int)v[1];
	zfp = (int)v[2];
	if (rd(fd, (char *)zstk, (unsigned)(zsp * sizeof(zword))) ||
	    rd(fd, (char *)zfr, (unsigned)(zfp * sizeof(struct frame))) ||
	    rd(fd, (char *)zmem, zdyn)) {
		close(fd);
		zfatal("save file truncated: the game state is lost");
	}
	close(fd);
	zpc = v[0];
	zmem[H_FLAGS2 + 1] = (zmem[H_FLAGS2 + 1] & ~0x03) | keep;
	zhdrset();
	return (1);
bad:
	close(fd);
	iomsg("That is not a zm save file.\n");
	return (0);
}

/* ------------------------------------------------------ start / end */

void
ioinit()
{
	if (!iodumb) {
		if (ioctl(0, TIOCGETP, &ttyold) < 0)
			iodumb = 1;
	}
	width = scrcols - 1;
	if (iodumb)
		return;
	ttynew = ttyold;
	ttynew.sg_flags |= CBREAK;
	ttynew.sg_flags &= ~ECHO;
	ioctl(0, TIOCSETP, &ttynew);
	ttyset = 1;
	ustat = (zver <= 3) ? 1 : 0;
	uh = 0;
	ioerase(-1);
	if (ustat)
		blank(1, 1);
	lrow = (zver >= 5) ? top() + 1 : scrrows;
	lcol = 0;
	cup(lrow, 1);
}

void
ioend()
{
	ioflush();
	if (ttyset) {
		cup(scrrows, 1);
		oc('\n');
		oflush();
		ioctl(0, TIOCSETP, &ttyold);
		ttyset = 0;
	}
	oflush();
}
